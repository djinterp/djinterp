/*******************************************************************************
* djinterp [test]                                                  test_each.hpp
*
* Tests that take their cases from a table, for the C++ face: any container
* or array as the source of a test's cases.
*   test_each_of(source) gives the struct dj_test_each c/test_each.h runs:
* for an array, a table over it; for a container, one that walks it from
* begin to end when the run starts, so it is counted then, not when written;
* for a dj_test_each, itself. The container must outlive the run: a
* temporary is refused. D_TEST_EACH (c/test_register.h) takes any of them in
* C++11 and later, and a spec row takes the address of a dj_test_each made
* by test_each_of (D_TEST_CASE_EACH).
*   test_param<T>() reads the case being run as a const T&; test_param_part
* <T>(i), part i of a product's case.
*   A typed test runs one body once for each type of a list: D_TEST_TYPED
* registers one, its body a template over TypeParam, and
* D_TEST_TYPED_DEFINE makes one for a spec row (D_TEST_CASE_TYPED). Each type
* is a case of its own, name[type], named by DTestTypeName<T>, which
* D_TEST_TYPE_NAME specializes: by default the type as the compiler names it
* (its typeid, demangled where the C++ library can, cv-qualifiers and
* references kept), else by its index, as the run's type_names may also
* ask.
*
* HOW TO USE
* ----------
*     static const std::vector<std::string> names = { "alpha", "beta" };
*
*     D_TEST_EACH(text, upper, "upper-cases each name", names)
*     {
*         const std::string& name = djinterp::test::test_param<std::string>();
*
*         D_TEST_EXPECT(is_upper(upper(name)));
*
*         return true;
*     }
*
*     D_TEST_TYPE_NAME(std::string, "string");
*
*     D_TEST_TYPED(values, zero, "a value made empty compares equal",
*                  int, double, std::string)
*     {
*         D_TEST_EXPECT(TypeParam{} == TypeParam());
*
*         return true;
*     }
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The options' each
* (c/test_each.h) says how a source's cases run, and type_names
* (--no-type-names) whether a typed test's cases are named for their types
* or by their index.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. D_CFG_TEST_EACH and
* D_CFG_TEST_TYPE_NAMES are c/test_each.h's.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/test_each.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SOURCES
    -------
    1.  A container's cases
    2.  test_each_of
2.  THE CASE BEING RUN
    ------------------
    1.  test_param
    2.  test_param_part
3.  TYPED TESTS
    -----------
    1.  DTestTypeName
    2.  A list's cases
    3.  D_TEST_TYPED
*/

#ifndef DJINTERP_TEST_EACH_HPP
#define DJINTERP_TEST_EACH_HPP 1

// djinterp
#include "../../../cpp/djinterp.hpp"    // framework root
#include "../../../env/env.h"           // D_ENV_LANG_*
#include "../config/c/cfg_test_suite.h"  // D_INTERNAL_TEST_SUITE_ENABLED
#include "../c/test_each.h"             // dj_test_each, d_test_param

// C++11 and later: below it, C's sources are the sources
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>   // std::size_t
#include <cstdlib>   // std::free
#include <iterator>  // std::begin, std::end, std::distance, std::advance
#include <memory>    // std::addressof
#include <string>    // std::string


// D_INTERNAL_TEST_TYPE_NAMES_RTTI
//   constant: 1 where the build has typeid, which gives a type its name.
#if ( defined(__cpp_rtti)  ||                                                 \
      defined(__GXX_RTTI)  ||                                                 \
      defined(_CPPRTTI) )
    #define D_INTERNAL_TEST_TYPE_NAMES_RTTI 1
    #include <typeinfo>  // typeid
#else
    #define D_INTERNAL_TEST_TYPE_NAMES_RTTI 0
#endif  // RTTI

// D_INTERNAL_TEST_TYPE_NAMES_DEMANGLE
//   constant: 1 where the C++ library can demangle that name.
#if ( (D_INTERNAL_TEST_TYPE_NAMES_RTTI) &&                                    \
      defined(__has_include) )
    #if __has_include(<cxxabi.h>)
        #include <cxxabi.h>  // abi::__cxa_demangle
        #define D_INTERNAL_TEST_TYPE_NAMES_DEMANGLE 1
    #endif
#endif
#ifndef D_INTERNAL_TEST_TYPE_NAMES_DEMANGLE
    #define D_INTERNAL_TEST_TYPE_NAMES_DEMANGLE 0
#endif  // D_INTERNAL_TEST_TYPE_NAMES_DEMANGLE

NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  SOURCES
//==============================================================================

// 1.1    A container's cases
//------------------------------------------------------------------------------
NS_INTERNAL

    /**
     * @brief A container's count: its elements from begin to end.
     *
     * @param[in] _source  the container, a `const Container*`.
     * @return the count.
     */
    template<typename Container>
    std::size_t
    test_each_container_count(
        const void* _source
    )
    {
        const Container& container = *static_cast<const Container*>(_source);

        return static_cast<std::size_t>(std::distance(std::begin(container),
                                                      std::end(container)));
    }

    /**
     * @brief A container's case: its element `_index` from begin.
     *
     * @param[in] _source   the container, a `const Container*`.
     * @param[in] _index    the case.
     * @param[in] _scratch  unused: an element is pointed at, not made.
     * @param[in] _size     unused.
     * @return the element, or `nullptr` past the end.
     */
    template<typename Container>
    const void*
    test_each_container_at(
        const void* _source,
        std::size_t _index,
        void*       _scratch,
        std::size_t _size
    )
    {
        const Container& container = *static_cast<const Container*>(_source);
        auto             at        = std::begin(container);

        (void)_scratch;
        (void)_size;

        // past the end, no case
        if (_index >= test_each_container_count<Container>(_source))
        {
            return nullptr;
        }

        std::advance(at,
                     static_cast<typename std::iterator_traits<
                         decltype(at)>::difference_type>(_index));

        return static_cast<const void*>(std::addressof(*at));
    }

NS_END  // internal

// 1.2    test_each_of
//------------------------------------------------------------------------------
/**
 * @brief A source as it is.
 *
 * @param[in] _each  the source.
 * @return a copy.
 */
inline
dj_test_each
test_each_of(
    const dj_test_each& _each
)
{
    return _each;
}

/**
 * @brief A table over an array.
 *
 * @param[in] _table  the array.
 * @return its source, its cases named by their index.
 */
template<typename Type,
         std::size_t Count>
dj_test_each
test_each_of(
    const Type (&_table)[Count]
)
{
    return dj_test_each{ static_cast<const void*>(_table),
                         Count,
                         sizeof(Type),
                         nullptr,
                         nullptr,
                         nullptr };
}

/**
 * @brief A source over a container, from begin to end, counted when the run
 *        starts.
 *
 * @param[in] _container  the container; it must outlive the run.
 * @param[in] _name       names a case; `nullptr` for its index.
 * @return its source.
 */
template<typename Container>
dj_test_each
test_each_of(
    const Container&  _container,
    fn_test_each_name _name = nullptr
)
{
    return dj_test_each{
        static_cast<const void*>(std::addressof(_container)),
        0u,
        0u,
        &internal::test_each_container_at<Container>,
        _name,
        &internal::test_each_container_count<Container> };
}

/**
 * @brief Refused: a temporary would be gone before its cases are read.
 *
 * @param[in] _container  the temporary.
 * @param[in] _name       names a case; `nullptr` for its index.
 * @return nothing, as it is deleted.
 */
template<typename Container>
dj_test_each
test_each_of(
    const Container&& _container,
    fn_test_each_name _name = nullptr
) = delete;


//==============================================================================
// 2.  THE CASE BEING RUN
//==============================================================================

// 2.1    test_param
//------------------------------------------------------------------------------
/**
 * @brief The case being run, as a `const Type&`.
 *
 * @return the case.
 *
 * @pre A case is being run, of a source whose cases are Types.
 */
template<typename Type>
const Type&
test_param()
{
    return *static_cast<const Type*>(d_test_param());
}

// 2.2    test_param_part
//------------------------------------------------------------------------------
/**
 * @brief Part `_part` of the case being run, a product's, as a
 *        `const Type&`.
 *
 * @param[in] _part  the part, from 0.
 * @return the part's case.
 *
 * @pre A product's case is being run, whose part `_part` holds Types.
 */
template<typename Type>
const Type&
test_param_part(
    std::size_t _part
)
{
    return *static_cast<const Type*>(d_test_param_part(_part));
}


//==============================================================================
// 3.  TYPED TESTS
//==============================================================================

// 3.1    DTestTypeName
//------------------------------------------------------------------------------
NS_INTERNAL

    // DTestTypeTag
    //   struct: a type carried whole, so its typeid keeps its cv-qualifiers
    // and its reference, which a type's own typeid drops.
    template<typename Type>
    struct DTestTypeTag
    {
    };

    /**
     * @brief A tag's typeid's name, as the type inside it: the compiler's
     *        name, demangled where the C++ library can, the tag's own name
     *        and its last bracket dropped.
     *
     * @warning Allocates.
     *
     * @param[in] _name  the tag's typeid's name.
     * @return the type's name; empty when it cannot be read.
     */
    inline
    std::string
    test_type_name_text(
        const char* _name
    )
    {
        static const char tag[] = "DTestTypeTag<";
        std::string       text  = (_name != nullptr) ? _name : "";

#if D_INTERNAL_TEST_TYPE_NAMES_DEMANGLE
        int         status = 0;
        char* const plain  = abi::__cxa_demangle(text.c_str(),
                                                 nullptr,
                                                 nullptr,
                                                 &status);

        // the demangled name, where it could be had
        if ( (plain != nullptr) &&
             (status == 0) )
        {
            text = plain;
        }

        std::free(plain);
#endif  // D_INTERNAL_TEST_TYPE_NAMES_DEMANGLE

        const std::string::size_type at = text.find(tag);
        const std::string::size_type to = text.rfind('>');

        // not a tag's name: none
        if ( (at == std::string::npos)  ||
             (to == std::string::npos)  ||
             (to < at + sizeof(tag) - 1u) )
        {
            return std::string();
        }

        text = text.substr(at + sizeof(tag) - 1u,
                           to - (at + sizeof(tag) - 1u));

        // the space a bracket's close leaves at its end
        while ( (!text.empty()) &&
                (text[text.size() - 1u] == ' ') )
        {
            text.erase(text.size() - 1u);
        }

        return text;
    }

NS_END  // internal

// DTestTypeName
//   struct: a typed test's case's name for a type: by default the type as
// the compiler names it (its typeid, demangled where the C++ library can,
// cv-qualifiers and references kept); none, so its index, in a build
// without typeid. Specialize it, or use D_TEST_TYPE_NAME, to give a type a
// name of its own: a name the same on every compiler, and short.
template<typename Type>
struct DTestTypeName
{
    /**
     * @brief The type's name.
     *
     * @return it, or `nullptr` for none, so the case's index.
     */
    static
    const char*
    name()
    {
#if D_INTERNAL_TEST_TYPE_NAMES_RTTI
        static const std::string text = internal::test_type_name_text(
            typeid(internal::DTestTypeTag<Type>).name());

        return (text.empty()) ? nullptr
                              : text.c_str();
#else
        return nullptr;
#endif  // D_INTERNAL_TEST_TYPE_NAMES_RTTI
    }
};

// 3.2    A list's cases
//------------------------------------------------------------------------------
NS_INTERNAL

    // DTestTypeCases
    //   struct: a list of types as a typed test's source (c/test_each.h): a
    // table of dj_test_type_cases, one a type, each its name and Body's run
    // for it, in the list's order.
    template<template<typename> class Body,
             typename...              Types>
    struct DTestTypeCases
    {
        /**
         * @brief The list's cases, made once.
         *
         * @return the table.
         */
        static
        const dj_test_type_case*
        table()
        {
            static const dj_test_type_case cases[] =
            {
                { &DTestTypeName<Types>::name,
                  &Body<Types>::run }...
            };

            return cases;
        }

        /**
         * @brief The list's source.
         *
         * @return a table over its cases, named by d_test_each_type_name.
         */
        static
        dj_test_each
        each()
        {
            return dj_test_each{ static_cast<const void*>(table()),
                                 sizeof...(Types),
                                 sizeof(dj_test_type_case),
                                 nullptr,
                                 &d_test_each_type_name,
                                 nullptr };
        }
    };

NS_END  // internal

NS_END  // test
NS_END  // djinterp

// D_TEST_TYPE_NAME
//   macro: names _type _text in a typed test's cases: DTestTypeName's
// specialization. At file scope, outside any namespace; a semicolon follows
// it.
#define D_TEST_TYPE_NAME(_type, _text)                                        \
    namespace djinterp                                                        \
    {                                                                         \
    namespace test                                                            \
    {                                                                         \
    template<>                                                                \
    struct DTestTypeName< _type >                                             \
    {                                                                         \
        static const char* name() { return (_text); }                        \
    };                                                                        \
    }                                                                         \
    }                                                                         \
    static_assert(true, "a type's name")

// 3.3    D_TEST_TYPED
//------------------------------------------------------------------------------
D_ENV_PP_VARIADIC_QUIET_BEGIN

// D_TEST_TYPED_DEFINE
//   macro: a typed test, _name, for each type of the list that follows the
// descriptor: _name##_types, its source, for a spec row's D_TEST_CASE_TYPED,
// then the head of its body, a bool () over TypeParam, which follows the
// macro.
#define D_TEST_TYPED_DEFINE(_name, ...)                                       \
    template<typename TypeParam>                                              \
    struct _name##_typed                                                      \
    {                                                                         \
        static bool run();                                                    \
    };                                                                        \
    static const struct dj_test_each _name##_types =                          \
        ::djinterp::test::internal::DTestTypeCases<_name##_typed,             \
                                                   __VA_ARGS__>::each();      \
    template<typename TypeParam>                                              \
    bool _name##_typed<TypeParam>::run()

// D_TEST_TYPED
//   macro: D_TEST for each type of the list that follows the descriptor,
// registered: one body, a bool () over TypeParam, which follows the macro,
// each type a case of its own, name[type] (D_TEST_TYPE_NAME), or by its
// index where the run asks. With D_CFG_TEST_ENABLED 0 the body is checked
// and not built.
#if D_INTERNAL_TEST_SUITE_ENABLED
    #define D_TEST_TYPED(_block, _name, _descriptor, ...)                     \
        template<typename TypeParam>                                          \
        struct D_INTERNAL_TEST_ID(typed, _block, _name)                       \
        {                                                                     \
            static bool run();                                                \
        };                                                                    \
        static const struct dj_test_each                                      \
            D_INTERNAL_TEST_ID(each, _block, _name) =                         \
                ::djinterp::test::internal::DTestTypeCases<                   \
                    D_INTERNAL_TEST_ID(typed, _block, _name),                 \
                    __VA_ARGS__>::each();                                     \
        D_INTERNAL_TEST_RECORD(_block, _name, _descriptor,                    \
                               &d_test_each_type_run,                         \
                               &D_INTERNAL_TEST_ID(each, _block, _name))      \
        template<typename TypeParam>                                          \
        bool D_INTERNAL_TEST_ID(typed, _block, _name)<TypeParam>::run()
#else
    #define D_TEST_TYPED(_block, _name, _descriptor, ...)                     \
        template<typename TypeParam>                                          \
        struct D_INTERNAL_TEST_ID(typed, _block, _name)                       \
        {                                                                     \
            static bool run();                                                \
        };                                                                    \
        template<typename TypeParam>                                          \
        bool D_INTERNAL_TEST_ID(typed, _block, _name)<TypeParam>::run()
#endif  // D_INTERNAL_TEST_SUITE_ENABLED

D_ENV_PP_VARIADIC_QUIET_END

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEST_EACH_HPP
