/*******************************************************************************
* djinterp [re_std]                                                     swap.hpp
*
* generic swap algorithm:
*   Exchanges the values of two objects of the same type. Provides
* both the scalar overload (swap(T&, T&)) and the array overload
* (swap(T(&)[N], T(&)[N])), which performs an element-wise swap.
*
*   Tiered implementation:
*     C++14+   constexpr, move-based, conditional noexcept
*     C++11    move-based, conditional noexcept (not constexpr - move
*              ctor + two assignments would be a multi-statement
*              constexpr body, not permitted before C++14)
*     C++98/03 copy-based, no qualifiers
*
*   This is the GENERIC swap. Type-specific overloads (such as
* re_std::swap(any&, any&) in any/any_swap.hpp) are found via ADL or
* unqualified-name lookup and take precedence per the usual two-step
* swap idiom.
*
*   IT GIVES WAY TO STD'S. Its two arguments have a type each, which must be the
* same, so that std's generic swap, with one type for the two, is the better
* match wherever a call finds both. So `using std::swap; swap(a, b);` takes what
* is re_std's and has no swap of its own, such as a re_std::complex, and so do
* std's algorithms, which call swap in this way; and the same with
* `using re_std::swap` takes a std::complex. re_std's own calls go through
* internal::swap_at, which asks argument-dependent lookup first, and uses
* re_std::swap where that finds none.
*
*   noexcept on C++11+ matches the standard's
*   noexcept(is_nothrow_move_constructible<T>::value &&
*           is_nothrow_move_assignable<T>::value)
* form. Because is_nothrow_move_constructible requires variadic
* templates, the conditional clause is gated on
* RE_STD_LANG_HAS_VARIADIC_TEMPLATES; on the rare
* rvalue-references-without-variadic-templates compiler, the swap
* function is unqualified rather than falsely noexcept.
*
* HOW TO USE
* ----------
*   Include this header for re_std::swap, part of re_std's <utility>.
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
* path:      /inc/re_std/cpp/utility/swap.hpp
* link(s):   TBA
* author(s): re_std team                                     created: 2026.04.30
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_UTILITY_SWAP_HPP
#define RE_STD_UTILITY_SWAP_HPP 1

// std
#include <cstddef>  // std::size_t
// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#include "../type_traits/enable_if.hpp"  // enable_if
#include "../type_traits/is_same.hpp"    // is_same

#if RE_STD_LANG_HAS_RVALUE_REFERENCES
    #include "move.hpp"  // move
#endif

#if RE_STD_LANG_HAS_VARIADIC_TEMPLATES
    #include "../type_traits/is_move_constructible.hpp"  // for swap to be there
    #include "../type_traits/is_move_assignable.hpp"     // is_move_assignable
    #include "../type_traits/is_nothrow_move_constructible.hpp"  // for noexcept
    #include "../type_traits/is_nothrow_move_assignable.hpp"  // for noexcept
#endif


namespace re_std
{

// forward declarations
template<typename Iter>
struct iterator_traits;  // iterator/iterator_traits.hpp, whose header includes
                         // this one; who exchanges proxies includes both

// =============================================================================
// SWAP - SCALAR
// =============================================================================

#if RE_STD_LANG_IS_CPP14_OR_HIGHER

    #if RE_STD_LANG_HAS_VARIADIC_TEMPLATES

        /**
         * @brief Exchanges _lhs and _rhs by moves: constexpr, noexcept when
         *        Type moves without throwing (C++14).
         *
         * @note    Not there for a Type that cannot be moved, so is_swappable
         *          says so.
         *
         * @param[in,out] _lhs  the first object.
         * @param[in,out] _rhs  the second object.
         */
        template<typename Type,
                 typename Other>
        RE_STD_CONSTEXPR
        typename enable_if<is_same<Type, Other>::value         &&
                           is_move_constructible<Type>::value  &&
                           is_move_assignable<Type>::value>::type
        swap(
            Type&  _lhs,
            Other& _rhs
        ) noexcept(
is_nothrow_move_constructible<Type>::value &&
is_nothrow_move_assignable<Type>::value)
        {
            Type tmp(re_std::move(_lhs));
            _lhs = re_std::move(_rhs);
            _rhs = re_std::move(tmp);

            return;
        }

    #else  // rvalue references but no variadic templates

        /**
         * @brief Exchanges _lhs and _rhs by moves: constexpr (C++14 without
         *        variadic templates).
         *
         * @note    No noexcept: the traits it needs want variadic templates.
         *
         * @param[in,out] _lhs  the first object.
         * @param[in,out] _rhs  the second object.
         */
        template<typename Type,
                 typename Other>
        RE_STD_CONSTEXPR
        typename enable_if<is_same<Type, Other>::value>::type
        swap(
            Type&  _lhs,
            Other& _rhs
        )
        {
            Type tmp(re_std::move(_lhs));
            _lhs = re_std::move(_rhs);
            _rhs = re_std::move(tmp);

            return;
        }

    #endif

#elif RE_STD_LANG_IS_CPP11_OR_HIGHER

    #if RE_STD_LANG_HAS_VARIADIC_TEMPLATES

        /**
         * @brief Exchanges _lhs and _rhs by moves: noexcept when Type moves
         *        without throwing (C++11).
         *
         * @note    Not there for a Type that cannot be moved, so is_swappable
         *          says so.
         *
         * @param[in,out] _lhs  the first object.
         * @param[in,out] _rhs  the second object.
         */
        template<typename Type,
                 typename Other>
        typename enable_if<is_same<Type, Other>::value         &&
                           is_move_constructible<Type>::value  &&
                           is_move_assignable<Type>::value>::type
        swap(
            Type&  _lhs,
            Other& _rhs
        ) noexcept(
is_nothrow_move_constructible<Type>::value &&
is_nothrow_move_assignable<Type>::value)
        {
            Type tmp(re_std::move(_lhs));
            _lhs = re_std::move(_rhs);
            _rhs = re_std::move(tmp);

            return;
        }

    #else  // rvalue references but no variadic templates

        /**
         * @brief Exchanges _lhs and _rhs by moves (C++11 without variadic
         *        templates).
         *
         * @param[in,out] _lhs  the first object.
         * @param[in,out] _rhs  the second object.
         */
        template<typename Type,
                 typename Other>
        typename enable_if<is_same<Type, Other>::value>::type
        swap(
            Type&  _lhs,
            Other& _rhs
        )
        {
            Type tmp(re_std::move(_lhs));
            _lhs = re_std::move(_rhs);
            _rhs = re_std::move(tmp);

            return;
        }

    #endif

#else

    /**
     * @brief Exchanges _lhs and _rhs by copies (C++98).
     *
     * @param[in,out] _lhs  the first object.
     * @param[in,out] _rhs  the second object.
     */
    template<typename Type,
             typename Other>
    typename enable_if<is_same<Type, Other>::value>::type
    swap(
        Type&  _lhs,
        Other& _rhs
    )
    {
        Type tmp(_lhs);
        _lhs = _rhs;
        _rhs = tmp;

        return;
    }

#endif

// =============================================================================
// SWAP - WHAT TWO ITERATORS ARE AT
// =============================================================================

namespace internal
{

    // swap_no, swap_yes
    //   type: two results of a probe, told apart by their size.
    typedef char swap_no;
    struct swap_yes
    {
        char bytes[2];
    };

    // swap_lvalue
    //   function: an lvalue for a probe's unevaluated operand; not defined.
    template<typename Type>
    Type& swap_lvalue();

    // swap_way
    //   struct: how two values are exchanged, as a type, to choose a function.
    template<int Way>
    struct swap_way
    {};

    // swap_adl
    //   namespace: where an unqualified swap is found by argument-dependent
    // lookup alone: the swap declared here hides re_std's from it.
    namespace swap_adl
    {

        // swap_hidden
        //   struct: a type no caller has.
        struct swap_hidden
        {};

        void
        swap(
            swap_hidden,
            swap_hidden
        );

        // swap_adl_finds
        //   trait: whether swap(*a, *b) is well-formed, for lvalues a and b of
        // the two types, by argument-dependent lookup. Two swaps neither of
        // which is better count as none.
        template<typename Iterator1,
                 typename Iterator2>
        struct swap_adl_finds
        {
            template<typename It1,
                     typename It2>
            static
            swap_yes
            m_test(
                char (*)[sizeof((swap(*swap_lvalue<It1>(),
                                      *swap_lvalue<It2>()),
                                 0))]
            );

            template<typename It1,
                     typename It2>
            static
            swap_no
            m_test(
                ...
            );

            enum
            {
                value = (sizeof(m_test<Iterator1, Iterator2>(0)) ==
                         sizeof(swap_yes))
            };
        };

        template<typename Iterator1,
                 typename Iterator2>
        RE_STD_CONSTEXPR_CPP14
        void
        swap_at_by(
            Iterator1& _a,
            Iterator2& _b,
            swap_way<1>
        ) RE_STD_NOEXCEPT_IF(noexcept(swap(*_a,
                                           *_b)))
        {
            swap(*_a,
                 *_b);

            return;
        }

    }  // swap_adl

    using swap_adl::swap_at_by;

    // swap_with_re_std
    //   namespace: where an unqualified swap finds re_std's too, which is less
    // specialized than any other, as the standard's rule of a using-declaration
    // before the call has it.
    namespace swap_with_re_std
    {

        using re_std::swap;

        // swap_finds
        //   trait: whether swap(*a, *b) is well-formed, for lvalues a and b of
        // the two types. Where argument-dependent lookup alone gives nothing it
        // is re_std's that is found, unless a swap is there that is deleted.
        template<typename Iterator1,
                 typename Iterator2>
        struct swap_finds
        {
            template<typename It1,
                     typename It2>
            static
            swap_yes
            m_test(
                char (*)[sizeof((swap(*swap_lvalue<It1>(),
                                      *swap_lvalue<It2>()),
                                 0))]
            );

            template<typename It1,
                     typename It2>
            static
            swap_no
            m_test(
                ...
            );

            enum
            {
                value = (sizeof(m_test<Iterator1, Iterator2>(0)) ==
                         sizeof(swap_yes))
            };
        };

    }  // swap_with_re_std

#if ( RE_STD_LANG_IS_CPP11_OR_HIGHER &&                                        \
      RE_STD_LANG_HAS_VARIADIC_TEMPLATES )

    // swap_exists
    //   trait: whether two lvalues of Type can be exchanged at all, and whether
    // without throwing: by the swap argument-dependent lookup finds, or by
    // moves. An array can when its elements can.
    template<typename Type,
             bool     ByAdl = (swap_adl::swap_adl_finds<Type*, Type*>::value !=
                               0)>
    struct swap_exists
    {
        static constexpr bool value =
            (swap_with_re_std::swap_finds<Type*, Type*>::value != 0);

        static constexpr bool nothrow =
            (is_nothrow_move_constructible<Type>::value &&
             is_nothrow_move_assignable<Type>::value);
    };

    template<typename Type>
    struct swap_exists<Type, true>
    {
        static constexpr bool value = true;

        static constexpr bool nothrow =
            noexcept(swap_adl::swap_at_by(*static_cast<Type**>(nullptr),
                                          *static_cast<Type**>(nullptr),
                                          swap_way<1>()));
    };

    template<typename    Type,
             std::size_t Size>
    struct swap_exists<Type[Size], false>
        : swap_exists<Type>
    {};

    template<typename    Type,
             std::size_t Size>
    struct swap_exists<Type[Size], true>
        : swap_exists<Type>
    {};

#endif

    // swap_is_same_lvalue
    //   trait: whether two iterators give lvalues of one type, which
    // re_std::swap takes.
    template<typename Iterator1,
             typename Iterator2>
    struct swap_is_same_lvalue
    {
        template<typename Type>
        static
        swap_yes
        m_same(
            Type&,
            Type&
        );

        template<typename It1,
                 typename It2>
        static
        swap_yes
        m_test(
            char (*)[sizeof(m_same(*swap_lvalue<It1>(),
                                   *swap_lvalue<It2>()))]
        );

        template<typename It1,
                 typename It2>
        static
        swap_no
        m_test(
            ...
        );

        enum
        {
            value = (sizeof(m_test<Iterator1, Iterator2>(0)) ==
                     sizeof(swap_yes))
        };
    };

}  // internal

// RE_STD_SWAP_ARRAY_RESULT, RE_STD_SWAP_ARRAY_NOEXCEPT
//   macro: the array swap's result, void and only for two arrays of one type of
// element, which can be swapped, and its noexcept; at C++98 the first asks for
// one type alone and the second is nothing.
#if ( RE_STD_LANG_IS_CPP11_OR_HIGHER &&                                        \
      RE_STD_LANG_HAS_VARIADIC_TEMPLATES )
    #define RE_STD_SWAP_ARRAY_RESULT(T, U)                                     \
        typename enable_if<is_same<T, U>::value  &&                            \
                           internal::swap_exists<T>::value>::type
    #define RE_STD_SWAP_ARRAY_NOEXCEPT(T)                                      \
        noexcept(internal::swap_exists<T>::nothrow)
#else
    #define RE_STD_SWAP_ARRAY_RESULT(T, U)                                     \
        typename enable_if<is_same<T, U>::value>::type
    #define RE_STD_SWAP_ARRAY_NOEXCEPT(T)
#endif

// the array swap, defined below: swap_at_by calls it for an array of arrays
#if RE_STD_LANG_IS_CPP14_OR_HIGHER
    template<typename    Type,
             typename    Other,
             std::size_t Size>
    RE_STD_CONSTEXPR
    RE_STD_SWAP_ARRAY_RESULT(Type, Other)
    swap(
        Type  (&_lhs)[Size],
        Other (&_rhs)[Size]
    ) RE_STD_SWAP_ARRAY_NOEXCEPT(Type);
#else
    template<typename    Type,
             typename    Other,
             std::size_t Size>
    RE_STD_SWAP_ARRAY_RESULT(Type, Other)
    swap(
        Type  (&_lhs)[Size],
        Other (&_rhs)[Size]
    ) RE_STD_SWAP_ARRAY_NOEXCEPT(Type);
#endif

namespace internal
{

    template<typename Iterator1,
             typename Iterator2>
    RE_STD_CONSTEXPR_CPP14
    void
    swap_at_by(
        Iterator1& _a,
        Iterator2& _b,
        swap_way<2>
    )
    {
        // unqualified, so that a deleted swap is not gone round
        using re_std::swap;

        swap(*_a,
             *_b);

        return;
    }

    template<typename Iterator1,
             typename Iterator2>
    RE_STD_CONSTEXPR_CPP14
    void
    swap_at_by(
        Iterator1& _a,
        Iterator2& _b,
        swap_way<3>
    )
    {
        // a proxy, as std::vector<bool>'s: by the value it stands for
        typename iterator_traits<Iterator1>::value_type tmp = *_a;

        *_a = *_b;
        *_b = tmp;

        return;
    }

    /**
     * @brief Exchanges *_a and *_b: by the swap argument-dependent lookup finds
     *        for them, or by re_std::swap where it finds none, or by value
     *        where they are no lvalues of one type.
     *
     * @param[in] _a  the first iterator, or pointer.
     * @param[in] _b  the second.
     */
    template<typename Iterator1,
             typename Iterator2>
    RE_STD_CONSTEXPR_CPP14
    void
    swap_at(
        Iterator1 _a,
        Iterator2 _b
    )
    {
        swap_at_by(_a,
                   _b,
                   swap_way<
                       swap_adl::swap_adl_finds<Iterator1, Iterator2>::value ?
                       1 :
                       (swap_is_same_lvalue<Iterator1, Iterator2>::value ?
                        2 : 3)>());

        return;
    }

}  // internal

// =============================================================================
// SWAP - ARRAY
// =============================================================================

#if RE_STD_LANG_IS_CPP14_OR_HIGHER

    /**
     * @brief Exchanges two arrays of one extent element by element: constexpr
     *        (C++14).
     *
     * @note    Not there for a Type that cannot be swapped; noexcept when
     *          swapping one is.
     *
     * @param[in,out] _lhs  the first array.
     * @param[in,out] _rhs  the second array.
     */
    template<typename    Type,
             typename    Other,
             std::size_t Size>
    RE_STD_CONSTEXPR
    RE_STD_SWAP_ARRAY_RESULT(Type, Other)
    swap(
        Type  (&_lhs)[Size],
        Other (&_rhs)[Size]
    ) RE_STD_SWAP_ARRAY_NOEXCEPT(Type)
    {
        for (std::size_t i = 0; i < Size; ++i)
        {
            internal::swap_at(_lhs + i,
                              _rhs + i);
        }

        return;
    }

#elif RE_STD_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Exchanges two arrays of one extent element by element (C++11).
     *
     * @param[in,out] _lhs  the first array.
     * @param[in,out] _rhs  the second array.
     */
    template<typename    Type,
             typename    Other,
             std::size_t Size>
    RE_STD_SWAP_ARRAY_RESULT(Type, Other)
    swap(
        Type  (&_lhs)[Size],
        Other (&_rhs)[Size]
    ) RE_STD_SWAP_ARRAY_NOEXCEPT(Type)
    {
        for (std::size_t i = 0; i < Size; ++i)
        {
            internal::swap_at(_lhs + i,
                              _rhs + i);
        }

        return;
    }

#else

    /**
     * @brief Exchanges two arrays of one extent element by element (C++98).
     *
     * @param[in,out] _lhs  the first array.
     * @param[in,out] _rhs  the second array.
     */
    template<typename    Type,
             typename    Other,
             std::size_t Size>
    RE_STD_SWAP_ARRAY_RESULT(Type, Other)
    swap(
        Type  (&_lhs)[Size],
        Other (&_rhs)[Size]
    ) RE_STD_SWAP_ARRAY_NOEXCEPT(Type)
    {
        for (std::size_t i = 0; i < Size; ++i)
        {
            internal::swap_at(_lhs + i,
                              _rhs + i);
        }

        return;
    }

#endif

#undef RE_STD_SWAP_ARRAY_RESULT
#undef RE_STD_SWAP_ARRAY_NOEXCEPT

namespace internal
{

    // swap_reference
    //   struct: a reference held as an iterator is, for swap_at.
    template<typename Type>
    struct swap_reference
    {
        Type& held;

        RE_STD_CONSTEXPR_CPP14
        Type&
        operator*() const RE_STD_NOEXCEPT
        {
            return held;
        }
    };

    /**
     * @brief Exchanges _a and _b as swap_at does what two iterators are at.
     *
     * @param[in,out] _a  the first object.
     * @param[in,out] _b  the second object.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP14
    void
    swap_values(
        Type& _a,
        Type& _b
    )
    {
        const swap_reference<Type> a = { _a };
        const swap_reference<Type> b = { _b };

        internal::swap_at(a,
                          b);

        return;
    }

}  // internal

}  // re_std


#endif  // RE_STD_UTILITY_SWAP_HPP
