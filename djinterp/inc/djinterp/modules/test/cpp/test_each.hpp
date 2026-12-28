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
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. The options' each
* (c/test_each.h) says how a source's cases run.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. D_CFG_TEST_EACH is c/test_each.h's.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/test_each.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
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
*/

#ifndef DJINTERP_TEST_EACH_HPP
#define DJINTERP_TEST_EACH_HPP 1

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../../../env/env.h"         // D_ENV_LANG_*
#include "../c/test_each.h"           // dj_test_each, d_test_param

// C++11 and later: below it, C's sources are the sources
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>   // std::size_t
#include <iterator>  // std::begin, std::end, std::distance, std::advance
#include <memory>    // std::addressof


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

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEST_EACH_HPP
