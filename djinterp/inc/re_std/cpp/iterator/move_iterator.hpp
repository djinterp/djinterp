/*******************************************************************************
* djinterp [re_std]                                            move_iterator.hpp
*
* move_iterator class header:
* iterator adaptor that wraps a base iterator and modifies dereference
* to yield rvalue references (xvalues) instead of lvalue references,
* so that algorithms operating on the adapted range will move-construct
* destination elements rather than copy.
*
* THE DEREFERENCE:
*   From C++20 * gives what ranges::iter_move gives for the wrapped iterator,
*   which an iterator can say for itself. Up to C++17, as std's then:
*     - if Iter::reference is a real reference type (T& or T const&),
*       move_iterator::reference = remove_reference<...>::type&&
*       (an xvalue when dereferenced).
*     - if Iter::reference is a value type (e.g. proxy iterator),
*       move_iterator::reference = Iter::reference UNCHANGED.
*       Casting a temporary to && would be undefined.
*
* surface:
*   - default ctor, value ctor, converting copy ctor from
*     move_iterator<U>
*   - operator*, operator->, operator[]
*   - operator++, --, +=, -=, +, -
*   - base()
*   - the standard six relational operators, and <=> from C++20
*   - iter_move and iter_swap, for the algorithms of ranges
*   - with move_sentinel (move_sentinel.hpp), == and -
*
* iterator_category is preserved from the wrapped iterator (so a
* move_iterator over a random-access iterator is itself random-access),
* and so, from C++20, is iterator_concept. A contiguous iterator's is
* random access: what * gives is no lvalue. Only the dereference
* semantics change.
*
* HOW TO USE
* ----------
*   Include this header for re_std::move_iterator and
* re_std::make_move_iterator, part of re_std's <iterator>; it needs C++11 or
* later.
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
* path:      /inc/re_std/cpp/iterator/move_iterator.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.08
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_MOVE_ITERATOR_HPP
#define RE_STD_ITERATOR_MOVE_ITERATOR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // conditional, enable_if, is_...
#include "../utility/declval.hpp"          // declval
#include "../utility/move.hpp"             // move
#include "./adaptor_members.hpp"           // adapted_category
#include "./algorithm_requirements.hpp"    // is_indirectly_swappable
#include "./iter_difference_t.hpp"         // iter_difference_t
#include "./iter_move.hpp"                 // ranges::iter_move
#include "./iter_swap.hpp"                 // ranges::iter_swap
#include "./iter_value_t.hpp"              // iter_value_t
#include "./iterator_traits.hpp"           // iterator_traits

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    #include "../compare/compare_three_way_result.hpp"   // the result of <=>
    #include "../compare/three_way_comparable_with.hpp"  // the concept
    #include "./iterator_concepts.hpp"                   // sized_sentinel_for
#endif


namespace re_std
{

namespace internal
{

    // move_reference_of
    //   trait: move_iterator's reference up to C++17: R unchanged, for a proxy
    // or by-value iterator.
    template<typename R>
    struct move_reference_of
    {
        // type
        //   type: R.
        typedef R type;
    };

    // move_reference_of<T&>
    //   trait: move_iterator's reference for an lvalue reference: T&&, an
    // xvalue when returned.
    template<typename T>
    struct move_reference_of<T&>
    {
        // type
        //   type: T&&.
        typedef T&& type;
    };

}  // internal

// move_iterator
//   class: iterator adaptor whose dereference yields an rvalue, so that
// algorithms move from the range.
template<typename Iter>
class move_iterator
    : public internal::adapted_category<Iter>
{
public:
    // iterator_type
    //   type: Iter, the iterator adapted.
    typedef Iter iterator_type;

    // value_type
    //   type: Iter's value type.
    typedef iter_value_t<Iter> value_type;

    // difference_type
    //   type: Iter's difference type.
    typedef iter_difference_t<Iter> difference_type;

    // pointer
    //   type: Iter itself.
    typedef Iter pointer;

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    // iterator_concept
    //   type: std's tag of the strongest concept that Iter models, up to random
    // access.
    typedef typename internal::concept_tag_of<Iter>::type iterator_concept;

    // reference
    //   type: what ranges::iter_move gives for an Iter.
    typedef iter_rvalue_reference_t<Iter> reference;

#else

    // reference
    //   type: the crux: an rvalue reference where Iter's reference is an lvalue
    // reference, else Iter's reference unchanged.
    typedef typename internal::move_reference_of
    <
        typename iterator_traits<Iter>::reference
    >::type                                                    reference;

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

protected:
    Iter current;

public:
    // ---- constructors ----

    /**
     * @brief Makes a move_iterator over a value-initialized iterator.
     */
    RE_STD_CONSTEXPR
    move_iterator()
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
        requires default_initializable<Iter>
#endif
        : current()
    {}

    /**
     * @brief Makes a move_iterator over _x.
     *
     * @param[in] _x  the iterator.
     */
    RE_STD_CONSTEXPR explicit
    move_iterator(
        iterator_type _x
    )
        : current(re_std::move(_x))
    {}

    /**
     * @brief Converts a move_iterator over a convertible iterator. One over
     *        another iterator is not taken.
     *
     * @param[in] _o  the other move_iterator.
     */
    template<typename U,
             typename = typename enable_if<
                 internal::converts_from<Iter, U>::value>::type>
    RE_STD_CONSTEXPR
    move_iterator(
        const move_iterator<U>& _o
    )
        : current(_o.base())
    {}

    /**
     * @brief Assigns from a move_iterator over a convertible iterator. One over
     *        another iterator is not taken.
     *
     * @param[in] _o  the other move_iterator.
     * @return *this.
     */
    template<typename U,
             typename = typename enable_if<
                 internal::assigns_from<Iter, U>::value>::type>
    RE_STD_CONSTEXPR_CPP14
    move_iterator& operator=(
        const move_iterator<U>& _o
    )
    {
        current = _o.base();

        return *this;
    }

    // ---- access ----

    /**
     * @brief Returns the wrapped iterator.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    const Iter& base() const& noexcept
    {
        return current;
    }

    /**
     * @brief Gives up the wrapped iterator, which may be one that is moved
     *        alone.
     *
     * @return it, moved from here.
     */
    RE_STD_CONSTEXPR_CPP14
    Iter base() &&
    {
        return re_std::move(current);
    }

    /**
     * @brief Dereferences as an rvalue.
     *
     * @return what ranges::iter_move gives for base(), or up to C++17 *base()
     *         as reference.
     */
    RE_STD_CONSTEXPR
    reference operator*() const
    {
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
        return ranges::iter_move(current);
#else
        // the static_cast<reference> handles both branches of
        // move_reference_of: for the reference branch it casts T& to
        // T&& (xvalue), for the value branch it's an identity cast.
        return static_cast<reference>(*current);
#endif
    }

    /**
     * @brief Returns the wrapped iterator, for member access.
     *
     * @note    Deprecated in C++20, as -> on a moved-from element means little.
     *
     * @return base().
     */
    RE_STD_CONSTEXPR
    pointer operator->() const
    {
        return current;
    }

    /**
     * @brief Returns the element _n ahead, as an rvalue.
     *
     * @param[in] _n  the distance.
     * @return *(*this + _n).
     */
    RE_STD_CONSTEXPR
    reference operator[](
        difference_type _n
    ) const
    {
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
        return ranges::iter_move(current + _n);
#else
        return static_cast<reference>(current[_n]);
#endif
    }

    // ---- arithmetic ----

    /**
     * @brief Steps forward.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    move_iterator& operator++()
    {
        ++current;

        return *this;
    }

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Steps forward (postfix).
     *
     * @return the iterator before; nothing, where Iter cannot go the same way
     *         again.
     */
    constexpr
    auto operator++(
        int
    )
    {
        if constexpr (forward_iterator<Iter>)
        {
            move_iterator r(*this);
            ++current;

            return r;
        }
        else
        {
            ++current;
        }
    }

#else

    /**
     * @brief Steps forward (postfix).
     *
     * @return the iterator before.
     */
    RE_STD_CONSTEXPR_CPP14
    move_iterator operator++(
        int
    )
    {
        move_iterator r = *this;
        ++current;

        return r;
    }

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Steps back.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    move_iterator& operator--()
    {
        --current;

        return *this;
    }

    /**
     * @brief Steps back (postfix).
     *
     * @return the iterator before.
     */
    RE_STD_CONSTEXPR_CPP14
    move_iterator operator--(
        int
    )
    {
        move_iterator r = *this;
        --current;

        return r;
    }

    /**
     * @brief Returns the move_iterator _n ahead.
     *
     * @param[in] _n  the distance.
     * @return the new iterator.
     */
    RE_STD_CONSTEXPR
    move_iterator operator+(
        difference_type _n
    ) const
    {
        return move_iterator(current + _n);
    }

    /**
     * @brief Moves forward by _n.
     *
     * @param[in] _n  the distance.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    move_iterator& operator+=(
        difference_type _n
    )
    {
        current += _n;

        return *this;
    }

    /**
     * @brief Returns the move_iterator _n back.
     *
     * @param[in] _n  the distance.
     * @return the new iterator.
     */
    RE_STD_CONSTEXPR
    move_iterator operator-(
        difference_type _n
    ) const
    {
        return move_iterator(current - _n);
    }

    /**
     * @brief Moves back by _n.
     *
     * @param[in] _n  the distance.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    move_iterator& operator-=(
        difference_type _n
    )
    {
        current -= _n;

        return *this;
    }

    // ---- for the algorithms of ranges ----

    /**
     * @brief Moves from the element that a move_iterator refers to, as its own
     *        iterator does.
     *
     * @param[in] _it  the move_iterator.
     * @return what ranges::iter_move gives for _it.base().
     */
    template<typename It = Iter>
    friend RE_STD_CONSTEXPR
    iter_rvalue_reference_t<It>
    iter_move(
        const move_iterator& _it
    ) noexcept(noexcept(ranges::iter_move(re_std::declval<const It&>())))
    {
        return ranges::iter_move(_it.current);
    }

    /**
     * @brief Exchanges the elements that two move_iterators refer to, as their
     *        own iterators do.
     *
     * @param[in] _x  the first.
     * @param[in] _y  the second.
     */
    template<typename Other,
             typename = typename enable_if<
                 internal::is_indirectly_swappable<Other,
                                                   Iter>::value>::type>
    friend RE_STD_CONSTEXPR_CPP14
    void
    iter_swap(
        const move_iterator&        _x,
        const move_iterator<Other>& _y
    ) noexcept(noexcept(ranges::iter_swap(re_std::declval<const Iter&>(),
                                          re_std::declval<const Other&>())))
    {
        ranges::iter_swap(_x.current, _y.base());

        return;
    }
};

// ---- non-member relational ----
//
// move_iterator's relational ops do NOT flip ordering (unlike
// reverse_iterator). They forward to the base iterators directly.

/**
 * @brief Compares the wrapped iterators of two move_iterators with ==.
 *
 * @param[in] _x  the left iterator.
 * @param[in] _y  the right iterator.
 * @return _x.base() == _y.base().
 */
template<typename A,
         typename B>
RE_STD_CONSTEXPR
RE_STD_INTERNAL_COMPARISON(A, ==, B)
operator==(
    const move_iterator<A>& _x,
    const move_iterator<B>& _y
)
{
    return _x.base() == _y.base();
}

/**
 * @brief Compares the wrapped iterators of two move_iterators with !=.
 *
 * @param[in] _x  the left iterator.
 * @param[in] _y  the right iterator.
 * @return !(_x == _y).
 */
template<typename A,
         typename B>
RE_STD_CONSTEXPR
RE_STD_INTERNAL_COMPARISON(A, ==, B)
operator!=(
    const move_iterator<A>& _x,
    const move_iterator<B>& _y
)
{
    return !(_x == _y);
}

/**
 * @brief Compares the wrapped iterators of two move_iterators with <.
 *
 * @param[in] _x  the left iterator.
 * @param[in] _y  the right iterator.
 * @return _x.base() < _y.base().
 */
template<typename A,
         typename B>
RE_STD_CONSTEXPR
RE_STD_INTERNAL_COMPARISON(A, <, B)
operator<(
    const move_iterator<A>& _x,
    const move_iterator<B>& _y
)
{
    return _x.base() < _y.base();
}

/**
 * @brief Compares the wrapped iterators of two move_iterators with >.
 *
 * @param[in] _x  the left iterator.
 * @param[in] _y  the right iterator.
 * @return _y < _x.
 */
template<typename A,
         typename B>
RE_STD_CONSTEXPR
RE_STD_INTERNAL_COMPARISON(B, <, A)
operator>(
    const move_iterator<A>& _x,
    const move_iterator<B>& _y
)
{
    return _y < _x;
}

/**
 * @brief Compares the wrapped iterators of two move_iterators with <=.
 *
 * @param[in] _x  the left iterator.
 * @param[in] _y  the right iterator.
 * @return !(_y < _x).
 */
template<typename A,
         typename B>
RE_STD_CONSTEXPR
RE_STD_INTERNAL_COMPARISON(B, <, A)
operator<=(
    const move_iterator<A>& _x,
    const move_iterator<B>& _y
)
{
    return !(_y < _x);
}

/**
 * @brief Compares the wrapped iterators of two move_iterators with >=.
 *
 * @param[in] _x  the left iterator.
 * @param[in] _y  the right iterator.
 * @return !(_x < _y).
 */
template<typename A,
         typename B>
RE_STD_CONSTEXPR
RE_STD_INTERNAL_COMPARISON(A, <, B)
operator>=(
    const move_iterator<A>& _x,
    const move_iterator<B>& _y
)
{
    return !(_x < _y);
}

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Orders the wrapped iterators of two move_iterators by <=>.
 *
 * @param[in] _x  the left iterator.
 * @param[in] _y  the right iterator.
 * @return _x.base() <=> _y.base().
 */
template<typename                     A,
         three_way_comparable_with<A> B>
constexpr
typename compare_three_way_result<A, B>::type
operator<=>(
    const move_iterator<A>& _x,
    const move_iterator<B>& _y
)
{
    return (_x.base() <=> _y.base());
}

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

// ---- non-member arithmetic ----

/**
 * @brief Returns the move_iterator _n ahead of _r, the distance on the left.
 *
 * @param[in] _n  the distance.
 * @param[in] _r  the iterator.
 * @return _r + _n.
 */
template<typename Iter>
RE_STD_CONSTEXPR
typename enable_if<
    is_same<decltype(re_std::declval<const Iter&>() +
                     re_std::declval<iter_difference_t<Iter> >()),
            Iter>::value,
    move_iterator<Iter> >::type
operator+(
    iter_difference_t<Iter>    _n,
    const move_iterator<Iter>& _r
)
{
    return _r + _n;
}

/**
 * @brief Measures the distance between two move_iterators.
 *
 * @param[in] _x  the left iterator.
 * @param[in] _y  the right iterator.
 * @return _x.base() - _y.base().
 */
template<typename A,
         typename B>
RE_STD_CONSTEXPR
auto
operator-(
    const move_iterator<A>& _x,
    const move_iterator<B>& _y
) -> decltype(_x.base() - _y.base())
{
    return _x.base() - _y.base();
}

// ---- make_move_iterator ----

/**
 * @brief Makes a move_iterator over _it.
 *
 * @param[in] _it  the iterator.
 * @return move_iterator<Iter>(_it).
 */
template<typename Iter>
RE_STD_CONSTEXPR
move_iterator<Iter>
make_move_iterator(
    Iter _it
)
{
    return move_iterator<Iter>(re_std::move(_it));
}

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// disable_sized_sentinel_for<move_iterator<A>, move_iterator<B>>
//   constant: true, unless the iterators inside tell their distance.
template<typename A,
         typename B>
    requires (!sized_sentinel_for<A, B>)
inline constexpr bool
disable_sized_sentinel_for<move_iterator<A>, move_iterator<B> > = true;

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_MOVE_ITERATOR_HPP
