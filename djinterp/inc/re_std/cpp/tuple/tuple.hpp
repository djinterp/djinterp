/*******************************************************************************
* djinterp [re_std]                                                    tuple.hpp
*
* tuple class header:
*   Fixed-size collection of heterogeneous values. A generalisation of
* `pair` to N elements. The re_std::tuple is layout-compatible with
* a recursive-inheritance scheme: tuple<T0, T1, T2> derives from
* tuple<T1, T2> derives from tuple<T2> derives from tuple<>.
*
*     tuple<int, char, double> t(1, 'x', 3.14);
*     get<0>(t);     // -> int&  (1)
*     get<1>(t);     // -> char& ('x')
*     get<double>(t);// -> double& (3.14)        (C++14+ by-type get)
*
*   DESIGN:
*   Each non-empty tuple instantiation inherits from a head holder
* (storing the first element) and the tail tuple (storing the rest).
* This gives:
*     - O(1) access to any element via static_cast to the appropriate
*       base.
*     - Empty Base Optimisation for empty element types.
*     - Trivial special members when every element type's special
*       members are trivial.
*
*   STORAGE FORMAT:
*   - tuple<>                 : empty struct (no members).
*   - tuple<T0, T1, ..., Tn-1>: derives from tuple_head<0, T0>
*                                and tuple<T1, ..., Tn-1>.
*
*   PORTABILITY:
*   Requires variadic templates and rvalue references (C++11+). The
* whole header is omitted on C++98/03; consumer code must gate on
* RE_STD_LANG_HAS_VARIADIC_TEMPLATES.
*
*   constexpr is applied opportunistically:
*   - The default and copy constructors are constexpr on C++11+.
*   - Element-wise constructors are constexpr.
*   - get<I>() and get<T>() are constexpr (via free-function form).
*   - Assignment is constexpr only on C++14+ (relaxed constexpr).
*
*   PAIR INTEROP:
*   The 2-element specialisation supports pair-converting copy and
* move construction plus pair-converting copy and move assignment.
* These template members are SFINAE-restricted to sizeof...(Tail)
* == 1 and require pair to be complete at the point of instantiation
* (a forward declaration is supplied above; the user must include
* "../utility/pair.hpp" before invoking).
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
* path:      /inc/re_std/cpp/tuple/tuple.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
0.  COMPATIBILITY
    -------------
1.  TUPLE
    -----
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
#include "../utility/special_member_param.hpp"    // copy_param, move_param
#include "../type_traits/integral_constant.hpp"   // integral_constant
#include "../type_traits/conditional.hpp"         // conditional
#include "../type_traits/enable_if.hpp"           // enable_if
#include "../type_traits/is_same.hpp"             // is_same
#include "../type_traits/is_constructible.hpp"    // is_constructible
#include "../type_traits/is_assignable.hpp"       // is_assignable
#include "../type_traits/is_copy_assignable.hpp"  // is_copy_assignable
#include "../type_traits/is_move_assignable.hpp"  // is_move_assignable
#include "../type_traits/is_nothrow_move_assignable.hpp"
#include "../type_traits/is_convertible.hpp"            // is_convertible
#include "../type_traits/is_nothrow_constructible.hpp"
#include "../type_traits/is_nothrow_assignable.hpp"     // is_nothrow_assignable
#include "../type_traits/is_empty.hpp"                  // is_empty
#include "../type_traits/is_final.hpp"                  // is_final
#include "../type_traits/decay.hpp"                     // U
#include "../type_traits/remove_reference.hpp"          // remove_reference
#include "../utility/swap.hpp"                          // internal::swap_values


//==============================================================================
// 0.  COMPATIBILITY
//==============================================================================
// in C++11 a constexpr member function is IMPLICITLY const. That makes the
// non-const and const accessor pairs below (head / head_ref / tail_ref)
// collapse into two functions differing only in return type - ill-formed,
// and it took every tuple down on the C++11 tier. C++14 dropped the
// implicit const, so the non-const halves are gated to C++14 and are
// simply non-constexpr on C++11.
namespace re_std
{
//   opened here 2026-08-25. This file previously began its
// namespaced content without opening re_std, so everything above
// the first closing brace lived at GLOBAL SCOPE, and that brace
// closed a namespace that was never opened.

// forward declarations
template<typename T1,
         typename T2>
struct pair;  // pair.hpp's; complete wherever a tuple converts from one

}  // re_std

namespace re_std
{

namespace internal
{

    // ------------------------------------------------------------------
    // tuple_head<I, T>
    //   class: holds the I-th element of a tuple. The index makes
    // each base distinct so that tuple<T, T, T> has three distinct
    // tuple_head bases, not one.
    //
    //   When T is empty and not final, EBO is applied by deriving
    // from T (giving zero-byte storage for empty types). Otherwise
    // T is held as a value member.
    // ------------------------------------------------------------------

    template<std::size_t I,
             typename T,
             bool UseEbo = ( is_empty<T>::value && !is_final<T>::value )>
    class tuple_head;

    // tuple_head<I, T, true>
    //   class: holds an element of empty class type by deriving from it, so
    // that it takes no space.
    template<std::size_t I,
             typename T>
    class tuple_head<I, T, true> : private T
    {
    public:
        /**
         * @brief Makes the holder of an element an empty class, held as a base,
         *        value-initialized.
         */
        RE_STD_CONSTEXPR
        tuple_head() RE_STD_NOEXCEPT
        {}

        /**
         * @brief Makes the holder of an element an empty class, held as a base,
         *        copying _v.
         *
         * @param[in] _v  the value.
         */
        RE_STD_CONSTEXPR
        tuple_head(
            const T& _v
        )
            : T(_v)
        {}

        /**
         * @brief Makes the holder of an element an empty class, held as a base,
         *        from _v forwarded.
         *
         * @param[in] _v  the value, forwarded.
         */
        template<typename U>
        RE_STD_CONSTEXPR
        tuple_head(
            U&& _v
        )
            : T(static_cast<U&&>(_v))
        {}

        /**
         * @brief Returns the element: the holder itself, being derived from it.
         *
         * @return a reference to the element.
         */
        RE_STD_CONSTEXPR_CPP14
        T& head() RE_STD_NOEXCEPT
        {
            return *this;
        }

        /**
         * @brief Returns the element of a const holder: the holder itself.
         *
         * @return a const reference to the element.
         */
        RE_STD_CONSTEXPR
        const T& head() const RE_STD_NOEXCEPT
        {
            return *this;
        }
    };

    // tuple_head<I, T, false>
    //   class: holds an element as the member m_value.
    template<std::size_t I,
             typename T>
    class tuple_head<I, T, false>
    {
    public:
        /**
         * @brief Makes the holder of an element held as a member,
         *        value-initialized.
         */
        RE_STD_CONSTEXPR
        tuple_head()
            : m_value()
        {}

        /**
         * @brief Makes the holder of an element held as a member, copying _v.
         *
         * @param[in] _v  the value.
         */
        RE_STD_CONSTEXPR
        tuple_head(
            const T& _v
        )
            : m_value(_v)
        {}

        /**
         * @brief Makes the holder of an element held as a member, from _v
         *        forwarded.
         *
         * @param[in] _v  the value, forwarded.
         */
        template<typename U>
        RE_STD_CONSTEXPR
        tuple_head(
            U&& _v
        )
            : m_value(static_cast<U&&>(_v))
        {}

        /**
         * @brief Returns the element.
         *
         * @return a reference to m_value.
         */
        RE_STD_CONSTEXPR_CPP14
        T& head() RE_STD_NOEXCEPT
        {
            return m_value;
        }

        /**
         * @brief Returns the element of a const holder.
         *
         * @return a const reference to m_value.
         */
        RE_STD_CONSTEXPR
        const T& head() const RE_STD_NOEXCEPT
        {
            return m_value;
        }

    private:
        T m_value;
    };

}  // internal


//==============================================================================
// 1.  TUPLE
//==============================================================================
// the forward declaration in tuple_size.hpp / tuple_element.hpp is
// matched here. The primary definition lives in this file.

template<typename... Types>
class tuple;

// -----------------------------------------------------------------------------
// i-a. EMPTY TUPLE: tuple<>
// -----------------------------------------------------------------------------

// tuple<>
//   class: the empty tuple.
template<>
class tuple<>
{
public:
    /**
     * @brief Makes the empty tuple.
     */
    RE_STD_CONSTEXPR
    tuple() RE_STD_NOEXCEPT
    {}

    /**
     * @brief Swaps two empty tuples: nothing to do.
     */
    void swap(
        tuple&
    ) RE_STD_NOEXCEPT
    {
        return;
    }
};

// -----------------------------------------------------------------------------
// i-b. NON-EMPTY TUPLE: tuple<Head, Tail...>
// -----------------------------------------------------------------------------
// recursive inheritance scheme. The element index is computed from
// the tail length so tuple_head<I, T> bases are distinct even when
// element types repeat.

// tuple<Head, Tail...>
//   class: a tuple of Head and Tail...: Head in its own base, Tail... in a
// tuple base.
template<typename Head,
         typename... Tail>
class tuple<Head, Tail...>
    : private internal::tuple_head<sizeof...(Tail), Head>,
      private tuple<Tail...>
{
private:
    // head_base
    //   type: the base holding Head.
    typedef internal::tuple_head<sizeof...(Tail), Head> head_base;

    // tail_base
    //   type: tuple<Tail...>, the base holding the rest.
    typedef tuple<Tail...>                                tail_base;

public:
    // ---------------------------------------------------------------
    // constructors
    // ---------------------------------------------------------------

    /**
     * @brief Makes a tuple with every element value-initialized.
     *
     * @pre Every element type is default-constructible.
     */
    RE_STD_CONSTEXPR
    tuple()
        : head_base(),
          tail_base()
    {}

    /**
     * @brief Makes a tuple copying each element from its argument.
     *
     * @param[in] _h  the first element's value.
     * @param[in] _t  the rest's values.
     */
    RE_STD_CONSTEXPR
    tuple(
        const Head&    _h,
        const Tail&... _t
    )
        : head_base(_h),
          tail_base(_t...)
    {}

    /**
     * @brief Makes a tuple from one argument per element, each forwarded and
     *        converted.
     *
     * @param[in] _h  the first element's value, forwarded.
     * @param[in] _t  the rest's values, forwarded.
     */
    template<typename UHead,
             typename... UTail,
             typename = typename enable_if<
                 ( sizeof...(UTail) == sizeof...(Tail) &&
                   is_constructible<Head, UHead&&>::value )
             >::type>
    RE_STD_CONSTEXPR
    tuple(
        UHead&&    _h,
        UTail&&... _t
    )
        : head_base(static_cast<UHead&&>(_h)),
          tail_base(static_cast<UTail&&>(_t)...)
    {}

    /**
     * @brief Makes a tuple from a tuple of convertible types, copying each
     *        element.
     *
     * @param[in] _other  the tuple to copy.
     */
    template<typename UHead,
             typename... UTail,
             typename = typename enable_if<
                 ( sizeof...(UTail) == sizeof...(Tail) &&
                   is_constructible<Head, const UHead&>::value )
             >::type>
    RE_STD_CONSTEXPR
    tuple(
        const tuple<UHead, UTail...>& _other
    )
        : head_base(_other.head_ref()),
          tail_base(_other.tail_ref())
    {}

    /**
     * @brief Makes a tuple from a tuple of convertible types, moving each
     *        element.
     *
     * @param[in] _other  the tuple to move from.
     */
    template<typename UHead,
             typename... UTail,
             typename = typename enable_if<
                 ( sizeof...(UTail) == sizeof...(Tail) &&
                   is_constructible<Head, UHead&&>::value )
             >::type>
    RE_STD_CONSTEXPR
    tuple(
        tuple<UHead, UTail...>&& _other
    )
        : head_base(static_cast<UHead&&>(_other.head_ref())),
          tail_base(static_cast<tuple<UTail...>&&>(_other.tail_ref()))
    {}

    /**
     * @brief Makes a two-element tuple from a pair, copying first and second.
     *
     * @note    For two-element tuples only. pair must be complete where it is
     *          used: include utility/pair.hpp, or pair_tuple_size.hpp or
     *          pair_get.hpp.
     *
     * @param[in] _p  the pair.
     */
    template<typename U1,
             typename U2,
             typename = typename enable_if<
                 ( sizeof...(Tail) == 1 &&
                   is_constructible<Head, const U1&>::value )
             >::type>
    RE_STD_CONSTEXPR
    tuple(
        const pair<U1, U2>& _p
    )
        : head_base(_p.first),
          tail_base(_p.second)
    {}

    /**
     * @brief Makes a two-element tuple from a pair rvalue, moving first and
     *        second.
     *
     * @note    For two-element tuples only.
     *
     * @param[in] _p  the pair.
     */
    template<typename U1,
             typename U2,
             typename = typename enable_if<
                 ( sizeof...(Tail) == 1 &&
                   is_constructible<Head, U1&&>::value )
             >::type>
    RE_STD_CONSTEXPR
    tuple(
        pair<U1, U2>&& _p
    )
        : head_base(static_cast<U1&&>(_p.first)),
          tail_base(static_cast<U2&&>(_p.second))
    {}

    // ---------------------------------------------------------------
    // assignment
    // ---------------------------------------------------------------

    /**
     * @brief Copy-assigns each element from _other.
     *
     * @param[in] _other  the tuple to copy.
     * @return *this.
     */
    tuple& operator=(
        typename re_std::internal::copy_param<
            tuple,
            ( is_copy_assignable<Head>::value &&
              is_copy_assignable<tail_base>::value )>::type _other
    )
    {
        head_ref() = _other.head_ref();
        tail_ref() = _other.tail_ref();

        return *this;
    }

    /**
     * @brief Move-assigns each element from _other.
     *
     * @param[in] _other  the tuple to move from.
     * @return *this.
     */
    tuple& operator=(
        typename re_std::internal::move_param<
            tuple,
            ( is_move_assignable<Head>::value &&
              is_move_assignable<tail_base>::value )>::type _other
    ) RE_STD_NOEXCEPT_IF(is_nothrow_move_assignable<Head>::value &&
                         is_nothrow_move_assignable<tail_base>::value)
    {
        head_ref() = static_cast<Head&&>(_other.head_ref());
        tail_ref() = static_cast<tail_base&&>(_other.tail_ref());

        return *this;
    }

    /**
     * @brief Copies a tuple element by element; defaulted.
     *
     * @note    Defaulting is right: each base is copyable exactly when its
     *          element is, so the generated definition is constrained as it
     *          should be, promising no more.
     */
    tuple(
        const tuple&
    ) = default;

    /**
     * @brief Moves element by element; noexcept when no element's move throws.
     */
    tuple(
        tuple&&
    ) = default;

    /**
     * @brief Copy-assigns each element from a tuple of convertible types.
     *
     * @param[in] _other  the tuple to copy.
     * @return *this.
     */
    template<typename UHead,
             typename... UTail>
    typename enable_if<
        sizeof...(UTail) == sizeof...(Tail),
        tuple&
    >::type operator=(
        const tuple<UHead, UTail...>& _other
    )
    {
        head_ref() = _other.head_ref();
        tail_ref() = _other.tail_ref();

        return *this;
    }

    /**
     * @brief Move-assigns each element from a tuple of convertible types.
     *
     * @param[in] _other  the tuple to move from.
     * @return *this.
     */
    template<typename UHead,
             typename... UTail>
    typename enable_if<
        sizeof...(UTail) == sizeof...(Tail),
        tuple&
    >::type operator=(
        tuple<UHead, UTail...>&& _other
    )
    {
        head_ref() = static_cast<UHead&&>(_other.head_ref());
        tail_ref() = static_cast<tuple<UTail...>&&>(_other.tail_ref());

        return *this;
    }

    /**
     * @brief Copy-assigns a two-element tuple from a pair: first to the head,
     *        second to the tail's head.
     *
     * @note    The two-element test goes through N, this member's own
     *          parameter, not sizeof...(Tail): a condition on the class's
     *          parameters alone is fixed when the member is declared, so
     *          enable_if would fail hard instead of removing the overload,
     *          which made every tuple<A, B> ill-formed and took tuple_cat with
     *          it.
     *
     * @param[in] _p  the pair.
     * @return *this.
     */
    template<typename U1,
             typename U2,
             std::size_t N = sizeof...(Tail)>
    typename enable_if<
        N == 1,
        tuple&
    >::type operator=(
        const pair<U1, U2>& _p
    )
    {
        head_ref() = _p.first;
        tail_ref().head_ref() = _p.second;

        return *this;
    }

    /**
     * @brief Move-assigns a two-element tuple from a pair rvalue.
     *
     * @param[in] _p  the pair.
     * @return *this.
     */
    template<typename U1,
             typename U2,
             std::size_t N = sizeof...(Tail)>
    typename enable_if<
        N == 1,
        tuple&
    >::type operator=(
        pair<U1, U2>&& _p
    )
    {
        head_ref() = static_cast<U1&&>(_p.first);
        tail_ref().head_ref() = static_cast<U2&&>(_p.second);

        return *this;
    }

    // ---------------------------------------------------------------
    // swap
    // ---------------------------------------------------------------

    /**
     * @brief Exchanges each element with _other's; of a reference, what it
     *        refers to.
     *
     * @note    noexcept when no element's swap throws.
     *
     * @param[in,out] _other  the tuple to exchange with.
     */
    void swap(
        tuple& _other
    ) RE_STD_NOEXCEPT_IF(
          internal::swap_exists<
              typename remove_reference<Head>::type>::nothrow &&
          noexcept(internal::swap_lvalue<tail_base>().swap(
              internal::swap_lvalue<tail_base>())))
    {
        internal::swap_values(head_ref(),
                              _other.head_ref());
        tail_ref().swap(_other.tail_ref());

        return;
    }

    // ---------------------------------------------------------------
    // internal accessors used by get() and by converting ctors of
    // sibling tuple instantiations. NOT part of the public API.
    // ---------------------------------------------------------------

    /**
     * @brief Returns the first element.
     *
     * @return a reference to the first element.
     */
    RE_STD_CONSTEXPR_CPP14
    Head& head_ref() RE_STD_NOEXCEPT
    {
        return head_base::head();
    }

    /**
     * @brief Returns the first element of a const tuple.
     *
     * @return a const reference to the first element.
     */
    RE_STD_CONSTEXPR
    const Head& head_ref() const RE_STD_NOEXCEPT
    {
        return head_base::head();
    }

    /**
     * @brief Returns the tuple of the rest: the base that holds it.
     *
     * @return a reference to the tail.
     */
    RE_STD_CONSTEXPR_CPP14
    tail_base& tail_ref() RE_STD_NOEXCEPT
    {
        return *this;
    }

    /**
     * @brief Returns the tuple of the rest of a const tuple.
     *
     * @return a const reference to the tail.
     */
    RE_STD_CONSTEXPR
    const tail_base& tail_ref() const RE_STD_NOEXCEPT
    {
        return *this;
    }
};

}  // re_std - inside the gate, like the opening it closes

#endif  // variadic templates && rvalue references


#endif  // RE_STD_TUPLE_HPP
