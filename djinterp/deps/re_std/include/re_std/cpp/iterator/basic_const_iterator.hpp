/*******************************************************************************
* re_std [iterator]                                     basic_const_iterator.hpp
*
* basic_const_iterator header:
*   Provides the C++23 re_std::basic_const_iterator<I> class. Wraps
* an underlying iterator I and presents its dereference as a
* const reference. Used internally by ranges::as_const_view and by
* the constant_range concept; usable directly by code that wants a
* const projection over an iterator.
*
*   REFERENCE-TYPE MAPPING:
*   - Underlying *it is T&        -> basic_const_iterator's *it is T const&
*   - Underlying *it is T&&       -> basic_const_iterator's *it is T const&&
*   - Underlying *it is T (prvalue, e.g. proxy iterator)
*                                 -> basic_const_iterator's *it is T
*     (prvalues are already immutable; the wrapper is a no-op cast)
*
*   COLOCATED:
*   - iter_const_reference_t<I> alias for the projected reference.
*
*   PORTABILITY:
*   - C++11+; depends on type_traits + iterator_traits only.
*   - Inherits underlying iterator_category. RA operations are
*     present unconditionally and lazy-instantiated; they compile
*     only when the underlying iterator supports them.
*
* HOW TO USE
* ----------
*   Include this header for re_std::basic_const_iterator,
* re_std::iter_const_reference and re_std::iter_const_reference_t, part of
* re_std's <iterator>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/iterator/basic_const_iterator.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ITER_CONST_REFERENCE_T HELPER
    -----------------------------
2.  BASIC_CONST_ITERATOR
    --------------------
*/

#ifndef RE_STD_ITERATOR_BASIC_CONST_ITERATOR_HPP
#define RE_STD_ITERATOR_BASIC_CONST_ITERATOR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"  // remove_reference, add_const,
                                           // conditional, is_lvalue_reference
#include "./iterator_traits.hpp"           // iterator_traits


namespace re_std
{
//==============================================================================
// 1.  ITER_CONST_REFERENCE_T HELPER
//==============================================================================

namespace internal
{

    // const_ref_projection<R>
    //   trait: maps the underlying iterator's reference type R to
    // its const-projected analogue.
    //   - R = T&     -> T const&
    //   - R = T&&    -> T const&&
    //   - R = T      -> T  (prvalues remain prvalues)
    template<typename R>
    struct const_ref_projection
    {
    private:
        // referent
        //   type: R without its reference.
        typedef typename remove_reference<R>::type referent;

        // const_referent
        //   type: the referent, const.
        typedef typename add_const<referent>::type const_referent;

    public:
        // type
        //   type: R made const: const referent& for an lvalue reference, const
        // referent&& for an rvalue reference, R itself for a prvalue.
        typedef typename conditional<
                              is_lvalue_reference<R>::value,
                              typename add_lvalue_reference<const_referent>::type,
                              typename conditional<
                                          is_rvalue_reference<R>::value,
                                          typename add_rvalue_reference<const_referent>::type,
                                          R   // prvalue: keep as-is
                                      >::type
                          >::type type;
    };
}  // internal
// iter_const_reference_t<I>
//   alias: the const-projected reference type yielded by
// dereferencing a basic_const_iterator<I>.
template<typename I>
struct iter_const_reference
{
    // type
    //   type: I's reference made const.
    typedef typename internal::const_ref_projection<
                          typename iterator_traits<I>::reference
                      >::type type;
};

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
template<typename I>
using iter_const_reference_t = typename iter_const_reference<I>::type;
#endif


//==============================================================================
// 2.  BASIC_CONST_ITERATOR
//==============================================================================

// basic_const_iterator<I>
//   class: wraps I and exposes its dereference as a const
// reference. All other operations delegate to the underlying I.
template<typename I>
class basic_const_iterator
{
public:
    // iterator_category
    //   type: I's iterator category.
    typedef typename iterator_traits<I>::iterator_category iterator_category;

    // value_type
    //   type: I's value type.
    typedef typename iterator_traits<I>::value_type value_type;

    // difference_type
    //   type: I's difference type.
    typedef typename iterator_traits<I>::difference_type difference_type;

    // reference
    //   type: I's reference made const.
    typedef iter_const_reference_t<I> reference;

    // pointer
    //   type: void: no pointer type is offered.
    typedef void pointer;

private:
    I m_it;

public:
    // ---- ctors -------------------------------------------------------

    /**
     * @brief Makes an iterator wrapping a value-initialized I.
     */
    RE_STD_CONSTEXPR
    basic_const_iterator()
        : m_it()
    {}

    /**
     * @brief Makes an iterator wrapping _it, giving const access through it.
     *
     * @param[in] _it  the iterator.
     */
    RE_STD_CONSTEXPR explicit
    basic_const_iterator(
        I _it
    )
        : m_it(_it)
    {}

    // ---- base accessor -----------------------------------------------

    /**
     * @brief Returns the wrapped iterator.
     *
     * @return a const reference to it.
     */
    RE_STD_CONSTEXPR
    I const& base() const RE_STD_NOEXCEPT
    {
        return m_it;
    }

    // ---- deref -------------------------------------------------------

    /**
     * @brief Dereferences the wrapped iterator as a const reference: for an
     *        lvalue reference it adds const; a prvalue passes through.
     *
     * @return static_cast<reference>(*base()).
     */
    RE_STD_CONSTEXPR
    reference operator*() const
    {
        return static_cast<reference>(*m_it);
    }

    // ---- forward / bidirectional ops ---------------------------------

    /**
     * @brief Steps forward.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    basic_const_iterator& operator++()
    {
        ++m_it;

        return *this;
    }

    /**
     * @brief Steps forward (postfix).
     *
     * @return the iterator before.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    basic_const_iterator operator++(
        int
    )
    {
        basic_const_iterator tmp = *this;
        ++m_it;

        return tmp;
    }

    /**
     * @brief Steps back.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    basic_const_iterator& operator--()
    {
        --m_it;

        return *this;
    }

    /**
     * @brief Steps back (postfix).
     *
     * @return the iterator before.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    basic_const_iterator operator--(
        int
    )
    {
        basic_const_iterator tmp = *this;
        --m_it;

        return tmp;
    }

    // ---- random-access ops -------------------------------------------

    /**
     * @brief Moves forward by _n.
     *
     * @param[in] _n  the distance.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    basic_const_iterator& operator+=(
        difference_type _n
    )
    {
        m_it += _n;

        return *this;
    }

    /**
     * @brief Moves back by _n.
     *
     * @param[in] _n  the distance.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    basic_const_iterator& operator-=(
        difference_type _n
    )
    {
        m_it -= _n;

        return *this;
    }

    /**
     * @brief Returns the iterator _n ahead.
     *
     * @param[in] _n  the distance.
     * @return the new iterator.
     */
    RE_STD_CONSTEXPR
    basic_const_iterator operator+(
        difference_type _n
    ) const
    {
        return basic_const_iterator(m_it + _n);
    }

    /**
     * @brief Returns the iterator _n ahead of _it, the distance on the left.
     *
     * @param[in] _n   the distance.
     * @param[in] _it  the iterator.
     * @return _it + _n.
     */
    friend RE_STD_CONSTEXPR
    basic_const_iterator operator+(
        difference_type      _n,
        basic_const_iterator _it
    )
    {
        return _it + _n;
    }

    /**
     * @brief Returns the iterator _n back.
     *
     * @param[in] _n  the distance.
     * @return the new iterator.
     */
    RE_STD_CONSTEXPR
    basic_const_iterator operator-(
        difference_type _n
    ) const
    {
        return basic_const_iterator(m_it - _n);
    }

    /**
     * @brief Measures the distance from _rhs.
     *
     * @param[in] _rhs  the other iterator.
     * @return base() - _rhs.base().
     */
    RE_STD_CONSTEXPR
    difference_type operator-(
        basic_const_iterator const& _rhs
    ) const
    {
        return m_it - _rhs.m_it;
    }

    /**
     * @brief Returns the element _n ahead, as a const reference.
     *
     * @param[in] _n  the distance.
     * @return static_cast<reference>(base()[_n]).
     */
    RE_STD_CONSTEXPR
    reference operator[](
        difference_type _n
    ) const
    {
        return static_cast<reference>(m_it[_n]);
    }

    // ---- comparisons -------------------------------------------------

    /**
     * @brief Compares the wrapped iterators with ==.
     *
     * @param[in] _r  the other iterator.
     * @return base() == _r.base().
     */
    RE_STD_CONSTEXPR
    bool operator==(
        basic_const_iterator const& _r
    ) const
    {
        return m_it == _r.m_it;
    }

    /**
     * @brief Compares the wrapped iterators with !=.
     *
     * @param[in] _r  the other iterator.
     * @return base() != _r.base().
     */
    RE_STD_CONSTEXPR
    bool operator!=(
        basic_const_iterator const& _r
    ) const
    {
        return m_it != _r.m_it;
    }

    /**
     * @brief Compares the wrapped iterators with <.
     *
     * @param[in] _r  the other iterator.
     * @return base() < _r.base().
     */
    RE_STD_CONSTEXPR
    bool operator<(
        basic_const_iterator const& _r
    ) const
    {
        return m_it < _r.m_it;
    }

    /**
     * @brief Compares the wrapped iterators with <=.
     *
     * @param[in] _r  the other iterator.
     * @return base() <= _r.base().
     */
    RE_STD_CONSTEXPR
    bool operator<=(
        basic_const_iterator const& _r
    ) const
    {
        return m_it <= _r.m_it;
    }

    /**
     * @brief Compares the wrapped iterators with >.
     *
     * @param[in] _r  the other iterator.
     * @return base() > _r.base().
     */
    RE_STD_CONSTEXPR
    bool operator>(
        basic_const_iterator const& _r
    ) const
    {
        return m_it > _r.m_it;
    }

    /**
     * @brief Compares the wrapped iterators with >=.
     *
     * @param[in] _r  the other iterator.
     * @return base() >= _r.base().
     */
    RE_STD_CONSTEXPR
    bool operator>=(
        basic_const_iterator const& _r
    ) const
    {
        return m_it >= _r.m_it;
    }

    // ---- cross-comparison with the underlying iterator ---------------

    /**
     * @brief Compares the wrapped iterator with _rhs, an iterator or sentinel
     *        of the underlying type: as_const_view's end test.
     *
     * @param[in] _rhs  the sentinel.
     * @return base() == _rhs.
     */
    template<typename S>
    RE_STD_CONSTEXPR
    bool operator==(
        S const& _rhs
    ) const
    {
        return m_it == _rhs;
    }

    /**
     * @brief Compares the wrapped iterator with _rhs for inequality.
     *
     * @param[in] _rhs  the sentinel.
     * @return base() != _rhs.
     */
    template<typename S>
    RE_STD_CONSTEXPR
    bool operator!=(
        S const& _rhs
    ) const
    {
        return m_it != _rhs;
    }

    /**
     * @brief Compares _lhs, an underlying sentinel, with the wrapped iterator.
     *
     * @param[in] _lhs  the sentinel.
     * @param[in] _rhs  the iterator.
     * @return _lhs == _rhs.base().
     */
    template<typename S>
    friend RE_STD_CONSTEXPR
    bool operator==(
        S const&                    _lhs,
        basic_const_iterator const& _rhs
    )
    {
        return _lhs == _rhs.m_it;
    }

    /**
     * @brief Compares _lhs, an underlying sentinel, with the wrapped iterator
     *        for inequality.
     *
     * @param[in] _lhs  the sentinel.
     * @param[in] _rhs  the iterator.
     * @return _lhs != _rhs.base().
     */
    template<typename S>
    friend RE_STD_CONSTEXPR
    bool operator!=(
        S const&                    _lhs,
        basic_const_iterator const& _rhs
    )
    {
        return _lhs != _rhs.m_it;
    }
};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_BASIC_CONST_ITERATOR_HPP
