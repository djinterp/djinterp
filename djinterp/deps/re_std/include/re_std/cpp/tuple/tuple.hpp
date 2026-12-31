/*******************************************************************************
* re_std [tuple]                                                       tuple.hpp
*
* tuple class header:
*   Fixed-size collection of heterogeneous values, a generalisation of `pair` to
* any number of elements.
*
*     tuple<int, char, double> t(1, 'x', 3.14);
*     get<0>(t);      // -> int&  (1)
*     get<1>(t);      // -> char& ('x')
*     get<double>(t); // -> double& (3.14)        (C++14+ by-type get)
*
*   DESIGN:
*   A tuple has one member, internal::tuple_storage, which has a base for each
* element (./tuple_storage.hpp). This gives:
*     - any element in one step, for the program and for the compiler,
*       however long the tuple is;
*     - no room for an element of an empty class, as long as another element
*       takes some;
*     - copies and moves that are trivial when every element's are, and from
*       C++20 on assignments too, unless an element is a reference: then a tuple
*       is a tuple of what is referred to, and assigning to it assigns to
*       those.
*
*   A CONSTRUCTOR is there only where every element can be made of what it is
* given, and is explicit where one of them would have to be asked for by name;
* an assignment is there only where every element can be assigned. What is asked
* is in ./tuple_param.hpp.
*
*   PORTABILITY:
*   Requires variadic templates and rvalue references (C++11+). The
* whole header is omitted on C++98/03; consumer code must gate on
* RE_STD_LANG_HAS_VARIADIC_TEMPLATES.
*
*     C++11+   all of C++23's: the constructors from values, from another tuple,
*              from a pair and from what stands for a tuple, an array or a
*              complex number, each with an allocator too, and the assignments
*              from the same, those to a const tuple of references among them.
*              constexpr constructors, and noexcept where the elements' own are.
*     C++17+   deduction guides.
*     C++20+   assignment and swap are constexpr too.
*     C++23+   a tuple or a pair that is no const one hands on its parts as they
*              are, not as const, and a reference that would be bound to what is
*              made for it alone is refused. Before C++23 this would change what
*              a call means that is right already.
*
*   PAIR INTEROP:
*   A tuple of two is made of a pair and assigned one. pair must be complete
* where that is done: include "../utility/pair.hpp", or <utility>.
*
* HOW TO USE
* ----------
*   Include this header for re_std::tuple and re_std::swap, part of re_std's
* <tuple>.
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
* path:      /include/re_std/cpp/tuple/tuple.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE EMPTY TUPLE
    ---------------
2.  TUPLE
    -----
3.  WHAT A TUPLE IS DEDUCED FROM
    ----------------------------
*/

#ifndef RE_STD_TUPLE_HPP
#define RE_STD_TUPLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// gate: tuple requires variadic templates + rvalue refs
#if ( RE_STD_LANG_HAS_VARIADIC_TEMPLATES &&                            \
      RE_STD_LANG_HAS_RVALUE_REFERENCES )

// std
#include <cstddef>  // size_t
// re_std
#include "../memory/allocator_arg.hpp"             // allocator_arg_t
#include "../type_traits/enable_if.hpp"            // enable_if
#include "../type_traits/is_copy_assignable.hpp"   // is_copy_assignable
#include "../type_traits/is_move_assignable.hpp"   // is_move_assignable
#include "../type_traits/is_nothrow_copy_constructible.hpp"     // the trait
#include "../type_traits/is_nothrow_default_constructible.hpp"  // the trait
#include "../type_traits/is_reference.hpp"         // is_reference
#include "../type_traits/negation.hpp"             // negation
#include "../type_traits/remove_cvref.hpp"         // remove_cvref
#include "../utility/forward.hpp"                  // forward
#include "../utility/make_integer_sequence.hpp"    // make_index_sequence
#include "../utility/move.hpp"                     // move
#include "../utility/special_member_param.hpp"     // copy_param, move_param
#include "./tuple_param.hpp"                       // tuple_from, tuple_takes
#include "./tuple_storage.hpp"                     // tuple_storage, _access


namespace re_std
{

// forward declarations
template<typename T1,
         typename T2>
struct pair;  // pair.hpp's; complete wherever a tuple converts from one

template<typename... Types>
class tuple;


//==============================================================================
// 1.  THE EMPTY TUPLE
//==============================================================================

// tuple<>
//   class: the empty tuple.
template<>
class tuple<>
{
public:
    /**
     * @brief Makes the empty tuple.
     */
    tuple() = default;

    /**
     * @brief Makes the empty tuple, for which an allocator is no use.
     */
    template<typename Allocator>
    RE_STD_CONSTEXPR
    tuple(
        allocator_arg_t,
        const Allocator&
    ) RE_STD_NOEXCEPT
    {}

    /**
     * @brief Copies the empty tuple, for which an allocator is no use.
     */
    template<typename Allocator>
    RE_STD_CONSTEXPR
    tuple(
        allocator_arg_t,
        const Allocator&,
        const tuple&
    ) RE_STD_NOEXCEPT
    {}

    /**
     * @brief Swaps two empty tuples: nothing to do.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    swap(
        tuple&
    ) RE_STD_NOEXCEPT
    {
        return;
    }

    /**
     * @brief Swaps two const empty tuples: nothing to do (C++23).
     */
    RE_STD_CONSTEXPR_CPP20
    void
    swap(
        const tuple&
    ) const RE_STD_NOEXCEPT
    {
        return;
    }
};


//==============================================================================
// 2.  TUPLE
//==============================================================================

// tuple
//   class: heterogeneous values, one for each of the Types.
template<typename... Types>
class tuple
{
private:
    friend struct internal::tuple_access;

    // types
    //   type: the list of them.
    typedef internal::tuple_types<Types...> types;

    // indices
    //   type: their numbers.
    typedef make_index_sequence<sizeof...(Types)> indices;

    // storage_type
    //   type: what has the elements.
    typedef internal::tuple_storage<indices, Types...> storage_type;

    storage_type m_storage;

public:
    // ---------------------------------------------------------------
    // constructors
    // ---------------------------------------------------------------

    /**
     * @brief Copies a tuple, element by element.
     *
     * @param[in] _other  the tuple to copy.
     */
    tuple(
        const tuple& _other
    ) = default;

    /**
     * @brief Moves a tuple, element by element: noexcept when none throws. An
     *        element that is a reference stays bound to what it is.
     *
     * @param[in,out] _other  the tuple to move from.
     */
    tuple(
        tuple&& _other
    ) = default;

    /**
     * @brief Makes a tuple with every element value-initialized.
     */
    template<typename Tag = allocator_arg_t,
             typename enable_if<
                 internal::tuple_of_nothing<Tag, Types...>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple() noexcept(
          internal::tuple_all<
              is_nothrow_default_constructible<Types>...>::value)
        : m_storage()
    {}

    /**
     * @brief As above, where an element's default constructor is explicit.
     */
    template<typename Tag = allocator_arg_t,
             typename enable_if<
                 internal::tuple_of_nothing<Tag, Types...>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    tuple() noexcept(
          internal::tuple_all<
              is_nothrow_default_constructible<Types>...>::value)
        : m_storage()
    {}

    /**
     * @brief Makes a tuple copying one value for each element.
     *
     * @param[in] _values  the values.
     */
    template<typename Asked = types,
             typename enable_if<
                 internal::tuple_from<
                     Asked,
                     internal::tuple_types<const Types&...>,
                     (sizeof...(Types) > 0)>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple(
        const Types&... _values
    ) noexcept(
          internal::tuple_all<
              is_nothrow_copy_constructible<Types>...>::value)
        : m_storage(internal::tuple_given(),
                    _values...)
    {}

    /**
     * @brief As above, where an element's copy constructor is explicit.
     *
     * @param[in] _values  the values.
     */
    template<typename Asked = types,
             typename enable_if<
                 internal::tuple_from<
                     Asked,
                     internal::tuple_types<const Types&...>,
                     (sizeof...(Types) > 0)>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    tuple(
        const Types&... _values
    ) noexcept(
          internal::tuple_all<
              is_nothrow_copy_constructible<Types>...>::value)
        : m_storage(internal::tuple_given(),
                    _values...)
    {}

    /**
     * @brief Makes a tuple of one value for each element, forwarding each.
     *
     * @param[in,out] _values  the values, forwarded.
     */
    template<typename... Others,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<Others&&...>,
                     internal::tuple_is_direct<
                         tuple,
                         types,
                         Others...>::value>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple(
        Others&&... _values
    ) noexcept(
          internal::tuple_from_nothrow<
              types,
              internal::tuple_types<Others&&...> >::value)
        : m_storage(internal::tuple_given(),
                    re_std::forward<Others>(_values)...)
    {}

    /**
     * @brief As above, where an element's constructor is explicit.
     *
     * @param[in,out] _values  the values, forwarded.
     */
    template<typename... Others,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<Others&&...>,
                     internal::tuple_is_direct<
                         tuple,
                         types,
                         Others...>::value>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    tuple(
        Others&&... _values
    ) noexcept(
          internal::tuple_from_nothrow<
              types,
              internal::tuple_types<Others&&...> >::value)
        : m_storage(internal::tuple_given(),
                    re_std::forward<Others>(_values)...)
    {}

#if RE_STD_LANG_IS_CPP23_OR_HIGHER

    /**
     * @brief Refuses values of which one would be made into something else for
     *        an element that is a reference, and be gone when the tuple is
     *        there.
     *
     * @param[in] _values  the values.
     */
    template<typename... Others,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<Others&&...>,
                     internal::tuple_is_direct<
                         tuple,
                         types,
                         Others...>::value>::dangles,
                 int>::type = 0>
    tuple(
        Others&&... _values
    ) = delete;

#endif  // RE_STD_LANG_IS_CPP23_OR_HIGHER

    /**
     * @brief Makes a tuple of a tuple of other types, copying each part.
     *
     * @param[in] _other  the tuple.
     */
    template<typename... Others,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<const Others&...>,
                     internal::tuple_is_apart<
                         types,
                         internal::tuple_types<Others...>,
                         const tuple<Others...>&>::value>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple(
        const tuple<Others...>& _other
    ) noexcept(
          internal::tuple_from_nothrow<
              types,
              internal::tuple_types<const Others&...> >::value)
        : tuple(internal::tuple_apart(),
                _other,
                indices())
    {}

    /**
     * @brief As above, where an element's constructor is explicit.
     *
     * @param[in] _other  the tuple.
     */
    template<typename... Others,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<const Others&...>,
                     internal::tuple_is_apart<
                         types,
                         internal::tuple_types<Others...>,
                         const tuple<Others...>&>::value>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    tuple(
        const tuple<Others...>& _other
    ) noexcept(
          internal::tuple_from_nothrow<
              types,
              internal::tuple_types<const Others&...> >::value)
        : tuple(internal::tuple_apart(),
                _other,
                indices())
    {}

    /**
     * @brief Makes a tuple of a tuple of other types, moving each part, or
     *        passing it on if it is a reference.
     *
     * @param[in,out] _other  the tuple.
     */
    template<typename... Others,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<Others&&...>,
                     internal::tuple_is_apart<
                         types,
                         internal::tuple_types<Others...>,
                         tuple<Others...>&&>::value>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple(
        tuple<Others...>&& _other
    ) noexcept(
          internal::tuple_from_nothrow<
              types,
              internal::tuple_types<Others&&...> >::value)
        : tuple(internal::tuple_apart(),
                re_std::move(_other),
                indices())
    {}

    /**
     * @brief As above, where an element's constructor is explicit.
     *
     * @param[in,out] _other  the tuple.
     */
    template<typename... Others,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<Others&&...>,
                     internal::tuple_is_apart<
                         types,
                         internal::tuple_types<Others...>,
                         tuple<Others...>&&>::value>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    tuple(
        tuple<Others...>&& _other
    ) noexcept(
          internal::tuple_from_nothrow<
              types,
              internal::tuple_types<Others&&...> >::value)
        : tuple(internal::tuple_apart(),
                re_std::move(_other),
                indices())
    {}

    /**
     * @brief Makes a tuple of a pair, if there are two elements, copying
     *        each part.
     *
     * @param[in] _other  the pair.
     */
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<const U1&, const U2&>>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple(
        const pair<U1, U2>& _other
    ) noexcept(
          internal::tuple_from_nothrow<
              types,
              internal::tuple_types<const U1&, const U2&> >::value)
        : tuple(internal::tuple_apart(),
                _other,
                indices())
    {}

    /**
     * @brief As above, where an element's constructor is explicit.
     *
     * @param[in] _other  the pair.
     */
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<const U1&, const U2&>>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    tuple(
        const pair<U1, U2>& _other
    ) noexcept(
          internal::tuple_from_nothrow<
              types,
              internal::tuple_types<const U1&, const U2&> >::value)
        : tuple(internal::tuple_apart(),
                _other,
                indices())
    {}

    /**
     * @brief Makes a tuple of a pair, if there are two elements, moving each
     *        part, or passing it on if it is a reference.
     *
     * @param[in,out] _other  the pair.
     */
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<U1&&, U2&&>>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple(
        pair<U1, U2>&& _other
    ) noexcept(
          internal::tuple_from_nothrow<
              types,
              internal::tuple_types<U1&&, U2&&> >::value)
        : tuple(internal::tuple_apart(),
                re_std::move(_other),
                indices())
    {}

    /**
     * @brief As above, where an element's constructor is explicit.
     *
     * @param[in,out] _other  the pair.
     */
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<U1&&, U2&&>>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    tuple(
        pair<U1, U2>&& _other
    ) noexcept(
          internal::tuple_from_nothrow<
              types,
              internal::tuple_types<U1&&, U2&&> >::value)
        : tuple(internal::tuple_apart(),
                re_std::move(_other),
                indices())
    {}

#if RE_STD_LANG_IS_CPP23_OR_HIGHER

    /**
     * @brief Makes a tuple of a tuple of other types, passing on each part
     *        as it is (C++23).
     *
     * @param[in,out] _other  the tuple.
     */
    template<typename... Others,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<Others&...>,
                     internal::tuple_is_apart<
                         types,
                         internal::tuple_types<Others...>,
                         tuple<Others...>&>::value>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple(
        tuple<Others...>& _other
    ) noexcept(
          internal::tuple_from_nothrow<
              types,
              internal::tuple_types<Others&...> >::value)
        : tuple(internal::tuple_apart(),
                _other,
                indices())
    {}

    /**
     * @brief As above, where an element's constructor is explicit.
     *
     * @param[in,out] _other  the tuple.
     */
    template<typename... Others,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<Others&...>,
                     internal::tuple_is_apart<
                         types,
                         internal::tuple_types<Others...>,
                         tuple<Others...>&>::value>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    tuple(
        tuple<Others...>& _other
    ) noexcept(
          internal::tuple_from_nothrow<
              types,
              internal::tuple_types<Others&...> >::value)
        : tuple(internal::tuple_apart(),
                _other,
                indices())
    {}

    /**
     * @brief Makes a tuple of a tuple of other types, passing on each part
     *        as a const rvalue (C++23).
     *
     * @param[in] _other  the tuple.
     */
    template<typename... Others,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<const Others&&...>,
                     internal::tuple_is_apart<
                         types,
                         internal::tuple_types<Others...>,
                         const tuple<Others...>&&>::value>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple(
        const tuple<Others...>&& _other
    ) noexcept(
          internal::tuple_from_nothrow<
              types,
              internal::tuple_types<const Others&&...> >::value)
        : tuple(internal::tuple_apart(),
                re_std::move(_other),
                indices())
    {}

    /**
     * @brief As above, where an element's constructor is explicit.
     *
     * @param[in] _other  the tuple.
     */
    template<typename... Others,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<const Others&&...>,
                     internal::tuple_is_apart<
                         types,
                         internal::tuple_types<Others...>,
                         const tuple<Others...>&&>::value>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    tuple(
        const tuple<Others...>&& _other
    ) noexcept(
          internal::tuple_from_nothrow<
              types,
              internal::tuple_types<const Others&&...> >::value)
        : tuple(internal::tuple_apart(),
                re_std::move(_other),
                indices())
    {}

    /**
     * @brief Makes a tuple of a pair, if there are two elements, passing on
     *        each part as it is (C++23).
     *
     * @param[in,out] _other  the pair.
     */
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<U1&, U2&>>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple(
        pair<U1, U2>& _other
    ) noexcept(
          internal::tuple_from_nothrow<
              types,
              internal::tuple_types<U1&, U2&> >::value)
        : tuple(internal::tuple_apart(),
                _other,
                indices())
    {}

    /**
     * @brief As above, where an element's constructor is explicit.
     *
     * @param[in,out] _other  the pair.
     */
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<U1&, U2&>>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    tuple(
        pair<U1, U2>& _other
    ) noexcept(
          internal::tuple_from_nothrow<
              types,
              internal::tuple_types<U1&, U2&> >::value)
        : tuple(internal::tuple_apart(),
                _other,
                indices())
    {}

    /**
     * @brief Makes a tuple of a pair, if there are two elements, passing on
     *        each part as a const rvalue (C++23).
     *
     * @param[in] _other  the pair.
     */
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<const U1&&, const U2&&>>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple(
        const pair<U1, U2>&& _other
    ) noexcept(
          internal::tuple_from_nothrow<
              types,
              internal::tuple_types<const U1&&, const U2&&> >::value)
        : tuple(internal::tuple_apart(),
                re_std::move(_other),
                indices())
    {}

    /**
     * @brief As above, where an element's constructor is explicit.
     *
     * @param[in] _other  the pair.
     */
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<const U1&&, const U2&&>>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    tuple(
        const pair<U1, U2>&& _other
    ) noexcept(
          internal::tuple_from_nothrow<
              types,
              internal::tuple_types<const U1&&, const U2&&> >::value)
        : tuple(internal::tuple_apart(),
                re_std::move(_other),
                indices())
    {}

#endif  // RE_STD_LANG_IS_CPP23_OR_HIGHER

    /**
     * @brief Makes a tuple of what stands for one, an array or a complex
     *        number, passing on each of its parts (C++23).
     *
     * @param[in,out] _like  the array or number, forwarded.
     */
    template<typename Like,
             typename enable_if<
                 internal::tuple_from_like<types, Like>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple(
        Like&& _like
    )
        : tuple(internal::tuple_apart(),
                re_std::forward<Like>(_like),
                indices())
    {}

    /**
     * @brief As above, where an element's constructor is explicit.
     *
     * @param[in,out] _like  the array or number, forwarded.
     */
    template<typename Like,
             typename enable_if<
                 internal::tuple_from_like<types, Like>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    tuple(
        Like&& _like
    )
        : tuple(internal::tuple_apart(),
                re_std::forward<Like>(_like),
                indices())
    {}

    // the same with an allocator, which goes to each element that has a use for
    // one, by its constructor that takes it

    /**
     * @brief Makes a tuple of nothing, with an allocator.
     *
     * @param[in] _allocator  the allocator.
     */
    template<typename Tag,
             typename Allocator,
             typename enable_if<
                 internal::tuple_of_nothing<Tag, Types...>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple(
        Tag,
        const Allocator& _allocator
    )
        : m_storage(allocator_arg_t(),
                    _allocator)
    {}

    /**
     * @brief As above, where an element's default constructor is explicit.
     *
     * @param[in] _allocator  the allocator.
     */
    template<typename Tag,
             typename Allocator,
             typename enable_if<
                 internal::tuple_of_nothing<Tag, Types...>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    tuple(
        Tag,
        const Allocator& _allocator
    )
        : m_storage(allocator_arg_t(),
                    _allocator)
    {}

    /**
     * @brief Makes a tuple copying one value for each element, with an
     *        allocator.
     *
     * @param[in] _allocator  the allocator.
     * @param[in] _values     the values.
     */
    template<typename Allocator,
             typename Asked = types,
             typename enable_if<
                 internal::tuple_from<
                     Asked,
                     internal::tuple_types<const Types&...>,
                     (sizeof...(Types) > 0)>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple(
        allocator_arg_t,
        const Allocator& _allocator,
        const Types&...  _values
    )
        : m_storage(allocator_arg_t(),
                    _allocator,
                    internal::tuple_given(),
                    _values...)
    {}

    /**
     * @brief As above, where an element's copy constructor is explicit.
     *
     * @param[in] _allocator  the allocator.
     * @param[in] _values     the values.
     */
    template<typename Allocator,
             typename Asked = types,
             typename enable_if<
                 internal::tuple_from<
                     Asked,
                     internal::tuple_types<const Types&...>,
                     (sizeof...(Types) > 0)>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    tuple(
        allocator_arg_t,
        const Allocator& _allocator,
        const Types&...  _values
    )
        : m_storage(allocator_arg_t(),
                    _allocator,
                    internal::tuple_given(),
                    _values...)
    {}

    /**
     * @brief Makes a tuple of one value for each element, forwarding each,
     *        with an allocator.
     *
     * @param[in]     _allocator  the allocator.
     * @param[in,out] _values     the values, forwarded.
     */
    template<typename    Allocator,
             typename... Others,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<Others&&...>,
                     internal::tuple_is_direct<
                         tuple,
                         types,
                         Others...>::value>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple(
        allocator_arg_t,
        const Allocator& _allocator,
        Others&&...      _values
    )
        : m_storage(allocator_arg_t(),
                    _allocator,
                    internal::tuple_given(),
                    re_std::forward<Others>(_values)...)
    {}

    /**
     * @brief As above, where an element's constructor is explicit.
     *
     * @param[in]     _allocator  the allocator.
     * @param[in,out] _values     the values, forwarded.
     */
    template<typename    Allocator,
             typename... Others,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<Others&&...>,
                     internal::tuple_is_direct<
                         tuple,
                         types,
                         Others...>::value>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    tuple(
        allocator_arg_t,
        const Allocator& _allocator,
        Others&&...      _values
    )
        : m_storage(allocator_arg_t(),
                    _allocator,
                    internal::tuple_given(),
                    re_std::forward<Others>(_values)...)
    {}

    /**
     * @brief Copies a tuple, with an allocator.
     *
     * @param[in] _allocator  the allocator.
     * @param[in] _other      the tuple to copy.
     */
    template<typename Allocator,
             typename Asked = types,
             typename enable_if<
                 internal::tuple_from<
                     Asked,
                     internal::tuple_types<const Types&...> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple(
        allocator_arg_t,
        const Allocator& _allocator,
        const tuple&     _other
    )
        : tuple(internal::tuple_apart(),
                _allocator,
                _other,
                indices())
    {}

    /**
     * @brief Moves a tuple, with an allocator.
     *
     * @param[in]     _allocator  the allocator.
     * @param[in,out] _other      the tuple to move from.
     */
    template<typename Allocator,
             typename Asked = types,
             typename enable_if<
                 internal::tuple_from<
                     Asked,
                     internal::tuple_types<Types&&...> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple(
        allocator_arg_t,
        const Allocator& _allocator,
        tuple&&          _other
    )
        : tuple(internal::tuple_apart(),
                _allocator,
                re_std::move(_other),
                indices())
    {}

    /**
     * @brief As above, with an allocator for the elements that take one.
     *
     * @param[in]     _allocator  the allocator.
     * @param[in    ] _other      the tuple.
     */
    template<typename    Allocator,
             typename... Others,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<const Others&...>,
                     internal::tuple_is_apart<
                         types,
                         internal::tuple_types<Others...>,
                         const tuple<Others...>&>::value>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple(
        allocator_arg_t,
        const Allocator&        _allocator,
        const tuple<Others...>& _other
    )
        : tuple(internal::tuple_apart(),
                _allocator,
                _other,
                indices())
    {}

    /**
     * @brief As above, where an element's constructor is explicit.
     *
     * @param[in]     _allocator  the allocator.
     * @param[in    ] _other      the tuple.
     */
    template<typename    Allocator,
             typename... Others,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<const Others&...>,
                     internal::tuple_is_apart<
                         types,
                         internal::tuple_types<Others...>,
                         const tuple<Others...>&>::value>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    tuple(
        allocator_arg_t,
        const Allocator&        _allocator,
        const tuple<Others...>& _other
    )
        : tuple(internal::tuple_apart(),
                _allocator,
                _other,
                indices())
    {}

    /**
     * @brief As above, with an allocator for the elements that take one.
     *
     * @param[in]     _allocator  the allocator.
     * @param[in,out] _other      the tuple.
     */
    template<typename    Allocator,
             typename... Others,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<Others&&...>,
                     internal::tuple_is_apart<
                         types,
                         internal::tuple_types<Others...>,
                         tuple<Others...>&&>::value>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple(
        allocator_arg_t,
        const Allocator&   _allocator,
        tuple<Others...>&& _other
    )
        : tuple(internal::tuple_apart(),
                _allocator,
                re_std::move(_other),
                indices())
    {}

    /**
     * @brief As above, where an element's constructor is explicit.
     *
     * @param[in]     _allocator  the allocator.
     * @param[in,out] _other      the tuple.
     */
    template<typename    Allocator,
             typename... Others,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<Others&&...>,
                     internal::tuple_is_apart<
                         types,
                         internal::tuple_types<Others...>,
                         tuple<Others...>&&>::value>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    tuple(
        allocator_arg_t,
        const Allocator&   _allocator,
        tuple<Others...>&& _other
    )
        : tuple(internal::tuple_apart(),
                _allocator,
                re_std::move(_other),
                indices())
    {}

    /**
     * @brief As above, with an allocator for the elements that take one.
     *
     * @param[in]     _allocator  the allocator.
     * @param[in    ] _other      the pair.
     */
    template<typename Allocator,
             typename U1,
             typename U2,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<const U1&, const U2&>>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple(
        allocator_arg_t,
        const Allocator&    _allocator,
        const pair<U1, U2>& _other
    )
        : tuple(internal::tuple_apart(),
                _allocator,
                _other,
                indices())
    {}

    /**
     * @brief As above, where an element's constructor is explicit.
     *
     * @param[in]     _allocator  the allocator.
     * @param[in    ] _other      the pair.
     */
    template<typename Allocator,
             typename U1,
             typename U2,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<const U1&, const U2&>>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    tuple(
        allocator_arg_t,
        const Allocator&    _allocator,
        const pair<U1, U2>& _other
    )
        : tuple(internal::tuple_apart(),
                _allocator,
                _other,
                indices())
    {}

    /**
     * @brief As above, with an allocator for the elements that take one.
     *
     * @param[in]     _allocator  the allocator.
     * @param[in,out] _other      the pair.
     */
    template<typename Allocator,
             typename U1,
             typename U2,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<U1&&, U2&&>>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple(
        allocator_arg_t,
        const Allocator& _allocator,
        pair<U1, U2>&&   _other
    )
        : tuple(internal::tuple_apart(),
                _allocator,
                re_std::move(_other),
                indices())
    {}

    /**
     * @brief As above, where an element's constructor is explicit.
     *
     * @param[in]     _allocator  the allocator.
     * @param[in,out] _other      the pair.
     */
    template<typename Allocator,
             typename U1,
             typename U2,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<U1&&, U2&&>>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    tuple(
        allocator_arg_t,
        const Allocator& _allocator,
        pair<U1, U2>&&   _other
    )
        : tuple(internal::tuple_apart(),
                _allocator,
                re_std::move(_other),
                indices())
    {}

#if RE_STD_LANG_IS_CPP23_OR_HIGHER

    /**
     * @brief As above, with an allocator for the elements that take one.
     *
     * @param[in]     _allocator  the allocator.
     * @param[in,out] _other      the tuple.
     */
    template<typename    Allocator,
             typename... Others,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<Others&...>,
                     internal::tuple_is_apart<
                         types,
                         internal::tuple_types<Others...>,
                         tuple<Others...>&>::value>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple(
        allocator_arg_t,
        const Allocator&  _allocator,
        tuple<Others...>& _other
    )
        : tuple(internal::tuple_apart(),
                _allocator,
                _other,
                indices())
    {}

    /**
     * @brief As above, where an element's constructor is explicit.
     *
     * @param[in]     _allocator  the allocator.
     * @param[in,out] _other      the tuple.
     */
    template<typename    Allocator,
             typename... Others,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<Others&...>,
                     internal::tuple_is_apart<
                         types,
                         internal::tuple_types<Others...>,
                         tuple<Others...>&>::value>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    tuple(
        allocator_arg_t,
        const Allocator&  _allocator,
        tuple<Others...>& _other
    )
        : tuple(internal::tuple_apart(),
                _allocator,
                _other,
                indices())
    {}

    /**
     * @brief As above, with an allocator for the elements that take one.
     *
     * @param[in]     _allocator  the allocator.
     * @param[in    ] _other      the tuple.
     */
    template<typename    Allocator,
             typename... Others,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<const Others&&...>,
                     internal::tuple_is_apart<
                         types,
                         internal::tuple_types<Others...>,
                         const tuple<Others...>&&>::value>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple(
        allocator_arg_t,
        const Allocator&         _allocator,
        const tuple<Others...>&& _other
    )
        : tuple(internal::tuple_apart(),
                _allocator,
                re_std::move(_other),
                indices())
    {}

    /**
     * @brief As above, where an element's constructor is explicit.
     *
     * @param[in]     _allocator  the allocator.
     * @param[in    ] _other      the tuple.
     */
    template<typename    Allocator,
             typename... Others,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<const Others&&...>,
                     internal::tuple_is_apart<
                         types,
                         internal::tuple_types<Others...>,
                         const tuple<Others...>&&>::value>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    tuple(
        allocator_arg_t,
        const Allocator&         _allocator,
        const tuple<Others...>&& _other
    )
        : tuple(internal::tuple_apart(),
                _allocator,
                re_std::move(_other),
                indices())
    {}

    /**
     * @brief As above, with an allocator for the elements that take one.
     *
     * @param[in]     _allocator  the allocator.
     * @param[in,out] _other      the pair.
     */
    template<typename Allocator,
             typename U1,
             typename U2,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<U1&, U2&>>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple(
        allocator_arg_t,
        const Allocator& _allocator,
        pair<U1, U2>&    _other
    )
        : tuple(internal::tuple_apart(),
                _allocator,
                _other,
                indices())
    {}

    /**
     * @brief As above, where an element's constructor is explicit.
     *
     * @param[in]     _allocator  the allocator.
     * @param[in,out] _other      the pair.
     */
    template<typename Allocator,
             typename U1,
             typename U2,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<U1&, U2&>>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    tuple(
        allocator_arg_t,
        const Allocator& _allocator,
        pair<U1, U2>&    _other
    )
        : tuple(internal::tuple_apart(),
                _allocator,
                _other,
                indices())
    {}

    /**
     * @brief As above, with an allocator for the elements that take one.
     *
     * @param[in]     _allocator  the allocator.
     * @param[in    ] _other      the pair.
     */
    template<typename Allocator,
             typename U1,
             typename U2,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<const U1&&, const U2&&>>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple(
        allocator_arg_t,
        const Allocator&     _allocator,
        const pair<U1, U2>&& _other
    )
        : tuple(internal::tuple_apart(),
                _allocator,
                re_std::move(_other),
                indices())
    {}

    /**
     * @brief As above, where an element's constructor is explicit.
     *
     * @param[in]     _allocator  the allocator.
     * @param[in    ] _other      the pair.
     */
    template<typename Allocator,
             typename U1,
             typename U2,
             typename enable_if<
                 internal::tuple_from<
                     types,
                     internal::tuple_types<const U1&&, const U2&&>>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    tuple(
        allocator_arg_t,
        const Allocator&     _allocator,
        const pair<U1, U2>&& _other
    )
        : tuple(internal::tuple_apart(),
                _allocator,
                re_std::move(_other),
                indices())
    {}

#endif  // RE_STD_LANG_IS_CPP23_OR_HIGHER

    /**
     * @brief Makes a tuple of what stands for one, with an allocator (C++23).
     *
     * @param[in]     _allocator  the allocator.
     * @param[in,out] _like       the array or number, forwarded.
     */
    template<typename Allocator,
             typename Like,
             typename enable_if<
                 internal::tuple_from_like<types, Like>::implicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    tuple(
        allocator_arg_t,
        const Allocator& _allocator,
        Like&&           _like
    )
        : tuple(internal::tuple_apart(),
                _allocator,
                re_std::forward<Like>(_like),
                indices())
    {}

    /**
     * @brief As above, where an element's constructor is explicit.
     *
     * @param[in]     _allocator  the allocator.
     * @param[in,out] _like       the array or number, forwarded.
     */
    template<typename Allocator,
             typename Like,
             typename enable_if<
                 internal::tuple_from_like<types, Like>::explicitly,
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    tuple(
        allocator_arg_t,
        const Allocator& _allocator,
        Like&&           _like
    )
        : tuple(internal::tuple_apart(),
                _allocator,
                re_std::forward<Like>(_like),
                indices())
    {}

private:
    /**
     * @brief Makes a tuple of the parts of something, each for the element that
     *        has its number.
     *
     * @param[in,out] _whole  what the parts are of, forwarded.
     */
    template<typename       Whole,
             std::size_t... At>
    RE_STD_CONSTEXPR
    tuple(
        internal::tuple_apart,
        Whole&& _whole,
        index_sequence<At...>
    )
        : m_storage(internal::tuple_given(),
                    internal::tuple_pieces<
                        typename remove_cvref<Whole>::type>::template part<At>(
                            re_std::forward<Whole>(_whole))...)
    {}

    /**
     * @brief Makes a tuple of the parts of something, with an allocator.
     *
     * @param[in]     _allocator  the allocator.
     * @param[in,out] _whole      what the parts are of, forwarded.
     */
    template<typename       Allocator,
             typename       Whole,
             std::size_t... At>
    RE_STD_CONSTEXPR
    tuple(
        internal::tuple_apart,
        const Allocator& _allocator,
        Whole&&          _whole,
        index_sequence<At...>
    )
        : m_storage(allocator_arg_t(),
                    _allocator,
                    internal::tuple_given(),
                    internal::tuple_pieces<
                        typename remove_cvref<Whole>::type>::template part<At>(
                            re_std::forward<Whole>(_whole))...)
    {}

    // ---------------------------------------------------------------
    // assignment
    // ---------------------------------------------------------------

    // given
    //   trait: how the elements that List has are given with a tuple.
    template<typename List>
    struct given
    {
        // to_lvalue, to_const, moved
        //   type: with one that is there to stay, with a const one, and with
        // one that is moved from.
        typedef typename internal::tuple_given_with<tuple&, List>::type
            to_lvalue;
        typedef typename internal::tuple_given_with<const tuple&, List>::type
            to_const;
        typedef typename internal::tuple_given_with<tuple&&, List>::type
            moved;
    };

    // m_copies, m_moves
    //   constant: whether each element can be assigned a copy, and whether each
    // can be moved to.
    static const bool m_copies =
        internal::tuple_all<is_copy_assignable<Types>...>::value;
    static const bool m_moves  =
        internal::tuple_all<is_move_assignable<Types>...>::value;

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    // m_plain
    //   constant: whether the assignments the language makes will do, which are
    // trivial where the elements' are: they will unless one is a reference.
    // Below C++20 a class cannot choose.
    static const bool m_plain  =
        internal::tuple_all<negation<is_reference<Types> >...>::value;

public:

    /**
     * @brief Copy-assigns each element.
     *
     * @param[in] _other  the tuple to copy.
     * @return *this.
     */
    tuple&
    operator=(
        const tuple& _other
    )
    requires (m_plain && m_copies) = default;

    /**
     * @brief Copy-assigns each element, through it if it is a reference.
     *
     * @param[in] _other  the tuple to copy.
     * @return *this.
     */
    constexpr
    tuple&
    operator=(
        const tuple& _other
    ) noexcept(
          internal::tuple_takes<
              internal::tuple_types<Types&...>,
              internal::tuple_types<const Types&...> >::nothrow)
    requires (!m_plain && m_copies)
    {
        internal::tuple_access::assign(*this,
                                       _other,
                                       indices());

        return *this;
    }

    /**
     * @brief Move-assigns each element.
     *
     * @param[in,out] _other  the tuple to move from.
     * @return *this.
     */
    tuple&
    operator=(
        tuple&& _other
    )
    requires (m_plain && m_moves) = default;

    /**
     * @brief Move-assigns each element, through it if it is a reference.
     *
     * @param[in,out] _other  the tuple to move from.
     * @return *this.
     */
    constexpr
    tuple&
    operator=(
        tuple&& _other
    ) noexcept(
          internal::tuple_takes<
              internal::tuple_types<Types&...>,
              internal::tuple_types<Types&&...> >::nothrow)
    requires (!m_plain && m_moves)
    {
        internal::tuple_access::assign(*this,
                                       re_std::move(_other),
                                       indices());

        return *this;
    }

#else

public:

    /**
     * @brief Copy-assigns each element, through it if it is a reference.
     *
     * @param[in] _other  the tuple to copy.
     * @return *this.
     */
    tuple&
    operator=(
        typename internal::copy_param<tuple, m_copies>::type _other
    ) noexcept(
          internal::tuple_takes<
              internal::tuple_types<Types&...>,
              internal::tuple_types<const Types&...> >::nothrow)
    {
        internal::tuple_access::assign(*this,
                                       _other,
                                       indices());

        return *this;
    }

    /**
     * @brief Move-assigns each element, through it if it is a reference.
     *
     * @param[in,out] _other  the tuple to move from.
     * @return *this.
     */
    tuple&
    operator=(
        typename internal::move_param<tuple, m_moves>::type _other
    ) noexcept(
          internal::tuple_takes<
              internal::tuple_types<Types&...>,
              internal::tuple_types<Types&&...> >::nothrow)
    {
        internal::tuple_access::assign(*this,
                                       re_std::move(_other),
                                       indices());

        return *this;
    }

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Copy-assigns to a const tuple, whose elements can be assigned to
     *        though it is const, as references can (C++23).
     *
     * @param[in] _other  the tuple to copy.
     * @return *this.
     */
    template<typename Asked = types,
             typename enable_if<
                 internal::tuple_takes<
                     typename given<Asked>::to_const,
                     typename given<Asked>::to_const>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    const tuple&
    operator=(
        const tuple& _other
    ) const
    {
        internal::tuple_access::assign(*this,
                                       _other,
                                       indices());

        return *this;
    }

    /**
     * @brief Move-assigns to a const tuple (C++23).
     *
     * @param[in,out] _other  the tuple to move from.
     * @return *this.
     */
    template<typename Asked = types,
             typename enable_if<
                 internal::tuple_takes<
                     typename given<Asked>::to_const,
                     typename given<Asked>::moved>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    const tuple&
    operator=(
        tuple&& _other
    ) const
    {
        internal::tuple_access::assign(*this,
                                       re_std::move(_other),
                                       indices());

        return *this;
    }

    /**
     * @brief Copy-assigns each element from a tuple of other types.
     *
     * @param[in] _other  the tuple to copy.
     * @return *this.
     */
    template<typename... Others,
             typename enable_if<
                 internal::tuple_takes<
                     internal::tuple_types<Types&...>,
                     internal::tuple_types<const Others&...> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    tuple&
    operator=(
        const tuple<Others...>& _other
    ) noexcept(
          internal::tuple_takes<
              internal::tuple_types<Types&...>,
              internal::tuple_types<const Others&...> >::nothrow)
    {
        internal::tuple_access::assign(*this,
                                       _other,
                                       indices());

        return *this;
    }

    /**
     * @brief Move-assigns each element from a tuple of other types, or passes
     *        it on if it is a reference.
     *
     * @param[in,out] _other  the tuple to move from.
     * @return *this.
     */
    template<typename... Others,
             typename enable_if<
                 internal::tuple_takes<
                     internal::tuple_types<Types&...>,
                     internal::tuple_types<Others&&...> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    tuple&
    operator=(
        tuple<Others...>&& _other
    ) noexcept(
          internal::tuple_takes<
              internal::tuple_types<Types&...>,
              internal::tuple_types<Others&&...> >::nothrow)
    {
        internal::tuple_access::assign(*this,
                                       re_std::move(_other),
                                       indices());

        return *this;
    }

    /**
     * @brief Copy-assigns to a const tuple from a tuple of other types (C++23).
     *
     * @param[in] _other  the tuple to copy.
     * @return *this.
     */
    template<typename... Others,
             typename enable_if<
                 internal::tuple_takes<
                     internal::tuple_types<const Types&...>,
                     internal::tuple_types<const Others&...> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    const tuple&
    operator=(
        const tuple<Others...>& _other
    ) const noexcept(
          internal::tuple_takes<
              internal::tuple_types<const Types&...>,
              internal::tuple_types<const Others&...> >::nothrow)
    {
        internal::tuple_access::assign(*this,
                                       _other,
                                       indices());

        return *this;
    }

    /**
     * @brief Move-assigns to a const tuple from a tuple of other types (C++23).
     *
     * @param[in,out] _other  the tuple to move from.
     * @return *this.
     */
    template<typename... Others,
             typename enable_if<
                 internal::tuple_takes<
                     internal::tuple_types<const Types&...>,
                     internal::tuple_types<Others&&...> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    const tuple&
    operator=(
        tuple<Others...>&& _other
    ) const noexcept(
          internal::tuple_takes<
              internal::tuple_types<const Types&...>,
              internal::tuple_types<Others&&...> >::nothrow)
    {
        internal::tuple_access::assign(*this,
                                       re_std::move(_other),
                                       indices());

        return *this;
    }

    /**
     * @brief Copy-assigns each element from a pair, if there are two.
     *
     * @param[in] _other  the pair to copy.
     * @return *this.
     */
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::tuple_takes<
                     internal::tuple_types<Types&...>,
                     internal::tuple_types<const U1&, const U2&> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    tuple&
    operator=(
        const pair<U1, U2>& _other
    ) noexcept(
          internal::tuple_takes<
              internal::tuple_types<Types&...>,
              internal::tuple_types<const U1&, const U2&> >::nothrow)
    {
        internal::tuple_access::assign(*this,
                                       _other,
                                       indices());

        return *this;
    }

    /**
     * @brief Move-assigns each element from a pair, if there are two, or passes
     *        it on if it is a reference.
     *
     * @param[in,out] _other  the pair to move from.
     * @return *this.
     */
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::tuple_takes<
                     internal::tuple_types<Types&...>,
                     internal::tuple_types<U1&&, U2&&> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    tuple&
    operator=(
        pair<U1, U2>&& _other
    ) noexcept(
          internal::tuple_takes<
              internal::tuple_types<Types&...>,
              internal::tuple_types<U1&&, U2&&> >::nothrow)
    {
        internal::tuple_access::assign(*this,
                                       re_std::move(_other),
                                       indices());

        return *this;
    }

    /**
     * @brief Copy-assigns to a const tuple from a pair (C++23).
     *
     * @param[in] _other  the pair to copy.
     * @return *this.
     */
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::tuple_takes<
                     internal::tuple_types<const Types&...>,
                     internal::tuple_types<const U1&, const U2&> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    const tuple&
    operator=(
        const pair<U1, U2>& _other
    ) const noexcept(
          internal::tuple_takes<
              internal::tuple_types<const Types&...>,
              internal::tuple_types<const U1&, const U2&> >::nothrow)
    {
        internal::tuple_access::assign(*this,
                                       _other,
                                       indices());

        return *this;
    }

    /**
     * @brief Move-assigns to a const tuple from a pair (C++23).
     *
     * @param[in,out] _other  the pair to move from.
     * @return *this.
     */
    template<typename U1,
             typename U2,
             typename enable_if<
                 internal::tuple_takes<
                     internal::tuple_types<const Types&...>,
                     internal::tuple_types<U1&&, U2&&> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    const tuple&
    operator=(
        pair<U1, U2>&& _other
    ) const noexcept(
          internal::tuple_takes<
              internal::tuple_types<const Types&...>,
              internal::tuple_types<U1&&, U2&&> >::nothrow)
    {
        internal::tuple_access::assign(*this,
                                       re_std::move(_other),
                                       indices());

        return *this;
    }

    /**
     * @brief Assigns each element from what stands for a tuple, an array or a
     *        complex number (C++23).
     *
     * @param[in,out] _other  the array or number, forwarded.
     * @return *this.
     */
    template<typename Like,
             typename enable_if<
                 internal::tuple_takes_like<
                     internal::tuple_types<Types&...>,
                     Like>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    tuple&
    operator=(
        Like&& _other
    ) noexcept(
          internal::tuple_takes_like<
              internal::tuple_types<Types&...>,
              Like>::nothrow)
    {
        internal::tuple_access::assign(*this,
                                       re_std::forward<Like>(_other),
                                       indices());

        return *this;
    }

    /**
     * @brief Assigns to a const tuple from what stands for one (C++23).
     *
     * @param[in,out] _other  the array or number, forwarded.
     * @return *this.
     */
    template<typename Like,
             typename enable_if<
                 internal::tuple_takes_like<
                     internal::tuple_types<const Types&...>,
                     Like>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    const tuple&
    operator=(
        Like&& _other
    ) const noexcept(
          internal::tuple_takes_like<
              internal::tuple_types<const Types&...>,
              Like>::nothrow)
    {
        internal::tuple_access::assign(*this,
                                       re_std::forward<Like>(_other),
                                       indices());

        return *this;
    }

    // ---------------------------------------------------------------
    // swap
    // ---------------------------------------------------------------

    /**
     * @brief Exchanges each element with _other's.
     *
     * @note    A template, so that a tuple whose elements cannot be swapped, as
     *          const ones cannot, can be instantiated whole. noexcept when no
     *          element's swap throws.
     *
     * @param[in,out] _other  the tuple to exchange with.
     */
    template<typename Asked = types,
             typename enable_if<
                 internal::tuple_swaps<
                     typename given<Asked>::to_lvalue>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    void
    swap(
        tuple& _other
    ) noexcept(
          internal::tuple_all<
              internal::tuple_swap_nothrow<Types&>...>::value)
    {
        internal::tuple_access::swap(*this,
                                     _other,
                                     indices());

        return;
    }

    /**
     * @brief Exchanges each element with _other's, in a const tuple whose
     *        elements can be swapped though it is const, as references can
     *        (C++23).
     *
     * @note    noexcept when no element's swap throws.
     *
     * @param[in] _other  the tuple to exchange with.
     */
    template<typename Asked = types,
             typename enable_if<
                 internal::tuple_swaps<
                     typename given<Asked>::to_const>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    void
    swap(
        const tuple& _other
    ) const noexcept(
          internal::tuple_all<
              internal::tuple_swap_nothrow<const Types&>...>::value)
    {
        internal::tuple_access::swap(*this,
                                     _other,
                                     indices());

        return;
    }
};


//==============================================================================
// 3.  WHAT A TUPLE IS DEDUCED FROM
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

// tuple(Types...)
//   guide: of one value for each element, by value: an array is a pointer, as
// in a call.
template<typename... Types>
tuple(
    Types...
)
    -> tuple<Types...>;

// tuple(pair<T1, T2>)
//   guide: of a pair, a tuple of its two.
template<typename T1,
         typename T2>
tuple(
    pair<T1, T2>
)
    -> tuple<T1, T2>;

// tuple(allocator_arg_t, Allocator, ...)
//   guide: the same with an allocator, and of a tuple.
template<typename    Allocator,
         typename... Types>
tuple(
    allocator_arg_t,
    Allocator,
    Types...
)
    -> tuple<Types...>;

template<typename Allocator,
         typename T1,
         typename T2>
tuple(
    allocator_arg_t,
    Allocator,
    pair<T1, T2>
)
    -> tuple<T1, T2>;

template<typename    Allocator,
         typename... Types>
tuple(
    allocator_arg_t,
    Allocator,
    tuple<Types...>
)
    -> tuple<Types...>;

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std

#endif  // variadic templates && rvalue references


#endif  // RE_STD_TUPLE_HPP
