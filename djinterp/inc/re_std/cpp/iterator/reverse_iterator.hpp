/*******************************************************************************
* djinterp [re_std]                                         reverse_iterator.hpp
*
* reverse_iterator class header:
* iterator adaptor that wraps a bidirectional (or random-access)
* iterator and presents the inverse traversal: ++r is conceptually
* --base, *r dereferences the element BEFORE the wrapped iterator's
* current position.
*
* the off-by-one rule:
*
*   reverse_iterator's stored base() points one PAST the logical
*   element it dereferences. So:
*
*       r.base() == it          implies *r == *(it - 1)
*
*   This is why rbegin() = reverse_iterator(end()) and rend() =
*   reverse_iterator(begin()): the past-the-end iterator becomes the
*   first reverse element, and begin becomes the past-the-end-of-
*   reverse position.
*
* surface:
*   - default ctor, value ctor, converting copy ctor from
*     reverse_iterator<U>
*   - operator*, operator->, operator[]
*   - operator++, --, +=, -=, +, -
*   - base()
*   - the standard six relational operators, and <=> from C++20
*   - iter_move and iter_swap, for the algorithms of ranges, from C++11
*
* levels: C++98 and up. Below C++11, operator- takes two reverse iterators
* over one iterator type, as std's did in C++98: the mixed form needs
* decltype to name its result.
*
* constexpr availability:
*   - non-mutating ops (default ctor, value ctor, base, etc.) are
*     `constexpr` on every tier from C++11+.
*   - mutating ops (op++, op--, op+=, op-=, even op*, op->, op[] —
*     because they internally mutate a local copy of base) are only
*     `constexpr` on C++14+. C++11 forbids constexpr non-static
*     non-const member functions, so they are unqualified there.
*
* HOW TO USE
* ----------
*   Include this header for re_std::iterator_type and re_std::operator, part of
* re_std's <iterator>.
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
* path:      /inc/re_std/cpp/iterator/reverse_iterator.hpp
* link(s):   TBA
* author(s): re_std contributors                             created: 2026.05.08
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_REVERSE_ITERATOR_HPP
#define RE_STD_ITERATOR_REVERSE_ITERATOR_HPP 1

// re_std
#include "../../config.hpp"       // RE_STD_* configuration
#include "./adaptor_members.hpp"  // capped_category
#include "./iterator_traits.hpp"  // iterator_traits

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // re_std
    #include "../type_traits/type_traits.hpp"  // enable_if, is_nothrow_...
    #include "./algorithm_requirements.hpp"    // is_indirectly_swappable
    #include "./iter_move.hpp"                 // ranges::iter_move
    #include "./iter_swap.hpp"                 // ranges::iter_swap
#endif

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // re_std
    #include "../compare/compare_three_way_result.hpp"   // the result of <=>
    #include "../compare/three_way_comparable_with.hpp"  // the concept
    #include "./iterator_concepts.hpp"                   // sized_sentinel_for
#endif


namespace re_std
{

// reverse_iterator
//   class: iterator adaptor that walks its iterator's range backwards.
template<typename Iter>
class reverse_iterator
{
public:
    // iterator_type
    //   type: Iter, the iterator adapted.
    typedef Iter iterator_type;

    // iterator_category
    //   type: Iter's iterator category, random access at most, by std's own
    // tag, so that std's algorithms and containers take the adaptor; re_std's
    // iterator_traits reads std's tags as its own.
    typedef typename internal::capped_category<
        typename iterator_traits<Iter>::iterator_category
    >::type iterator_category;

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    // iterator_concept
    //   type: std's random_access_iterator_tag, if Iter is such a one, or else
    // its bidirectional_iterator_tag.
    typedef typename conditional<random_access_iterator<Iter>,
                                 internal::std_random_access_tag,
                                 internal::std_bidirectional_tag
    >::type iterator_concept;

    // value_type
    //   type: Iter's value type.
    typedef iter_value_t<Iter> value_type;

    // difference_type
    //   type: Iter's difference type.
    typedef iter_difference_t<Iter> difference_type;

    // reference
    //   type: Iter's reference.
    typedef iter_reference_t<Iter> reference;

#else

    // value_type
    //   type: Iter's value type.
    typedef typename iterator_traits<Iter>::value_type value_type;

    // difference_type
    //   type: Iter's difference type.
    typedef typename iterator_traits<Iter>::difference_type difference_type;

    // reference
    //   type: Iter's reference.
    typedef typename iterator_traits<Iter>::reference reference;

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

    // pointer
    //   type: Iter's pointer.
    typedef typename iterator_traits<Iter>::pointer pointer;

protected:
    Iter current;

public:
    // ---- constructors ----

    /**
     * @brief Makes a reverse_iterator over a value-initialized iterator.
     */
    RE_STD_CONSTEXPR
    reverse_iterator()
        : current()
    {}

    /**
     * @brief Makes a reverse_iterator over _x: it refers to the element before
     *        _x.
     *
     * @param[in] _x  the iterator.
     */
    RE_STD_CONSTEXPR explicit
    reverse_iterator(
        iterator_type _x
    )
        : current(_x)
    {}

    /**
     * @brief Converts a reverse_iterator over a convertible iterator. From
     *        C++11 one over another iterator is not taken.
     *
     * @param[in] _o  the other reverse_iterator.
     */
    template<typename U
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
             ,
             typename = typename enable_if<
                 internal::converts_from<Iter, U>::value>::type
#endif
             >
    RE_STD_CONSTEXPR
    reverse_iterator(
        const reverse_iterator<U>& _o
    )
        : current(_o.base())
    {}

    /**
     * @brief Assigns from a reverse_iterator over a convertible iterator. From
     *        C++11 one over another iterator is not taken.
     *
     * @param[in] _o  the other reverse_iterator.
     * @return *this.
     */
    template<typename U
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
             ,
             typename = typename enable_if<
                 internal::assigns_from<Iter, U>::value>::type
#endif
             >
    RE_STD_CONSTEXPR_CPP14
    reverse_iterator& operator=(
        const reverse_iterator<U>& _o
    )
    {
        current = _o.base();

        return *this;
    }

    // ---- access ----

    /**
     * @brief Returns the wrapped iterator, one past the element this one refers
     *        to.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR
    iterator_type base() const
    {
        return current;
    }

    /**
     * @brief Dereferences the element before the wrapped iterator, which points
     *        one past it.
     *
     * @return *prev(base()).
     */
    RE_STD_CONSTEXPR_CPP14
    reference operator*() const
    {
        // off-by-one: r.current points one past the logical element.
        Iter tmp = current;

        return *--tmp;
    }

    /**
     * @brief Returns a pointer to the element before the wrapped iterator.
     *
     * @return the pointer, through m_to_pointer.
     */
    RE_STD_CONSTEXPR_CPP14
    pointer operator->() const
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
        requires (internal::has_arrow<Iter>::value)
#endif
    {
        Iter tmp = current;
        --tmp;

        return m_to_pointer(tmp);
    }

    /**
     * @brief Returns the element _n further on in reverse order.
     *
     * @param[in] _n  the distance.
     * @return *(*this + _n).
     */
    RE_STD_CONSTEXPR_CPP14
    reference operator[](
        difference_type _n
    ) const
    {
        return *(*this + _n);
    }

    // ---- arithmetic ----

    /**
     * @brief Steps forward in reverse order: the wrapped iterator back.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    reverse_iterator& operator++()
    {
        --current;

        return *this;
    }

    /**
     * @brief Steps forward in reverse order (postfix).
     *
     * @return the iterator before.
     */
    RE_STD_CONSTEXPR_CPP14
    reverse_iterator operator++(
        int
    )
    {
        reverse_iterator r = *this;
        --current;

        return r;
    }

    /**
     * @brief Steps back in reverse order: the wrapped iterator forward.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    reverse_iterator& operator--()
    {
        ++current;

        return *this;
    }

    /**
     * @brief Steps back in reverse order (postfix).
     *
     * @return the iterator before.
     */
    RE_STD_CONSTEXPR_CPP14
    reverse_iterator operator--(
        int
    )
    {
        reverse_iterator r = *this;
        ++current;

        return r;
    }

    /**
     * @brief Returns the reverse_iterator _n further on.
     *
     * @param[in] _n  the distance.
     * @return reverse_iterator(base() - _n).
     */
    RE_STD_CONSTEXPR_CPP14
    reverse_iterator operator+(
        difference_type _n
    ) const
    {
        return reverse_iterator(current - _n);
    }

    /**
     * @brief Moves _n further on.
     *
     * @param[in] _n  the distance.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    reverse_iterator& operator+=(
        difference_type _n
    )
    {
        current -= _n;

        return *this;
    }

    /**
     * @brief Returns the reverse_iterator _n back.
     *
     * @param[in] _n  the distance.
     * @return reverse_iterator(base() + _n).
     */
    RE_STD_CONSTEXPR_CPP14
    reverse_iterator operator-(
        difference_type _n
    ) const
    {
        return reverse_iterator(current + _n);
    }

    /**
     * @brief Moves _n back.
     *
     * @param[in] _n  the distance.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    reverse_iterator& operator-=(
        difference_type _n
    )
    {
        current += _n;

        return *this;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // ---- for the algorithms of ranges ----

    /**
     * @brief Moves from the element that a reverse_iterator refers to, as its
     *        own iterator does.
     *
     * @param[in] _it  the reverse_iterator.
     * @return what ranges::iter_move gives for the iterator one before.
     */
    template<typename It = Iter>
    friend RE_STD_CONSTEXPR_CPP14
    iter_rvalue_reference_t<It>
    iter_move(
        const reverse_iterator& _it
    ) noexcept(( (is_nothrow_copy_constructible<It>::value) &&
                 (noexcept(ranges::iter_move(--re_std::declval<It&>()))) ))
    {
        It tmp = _it.base();

        return ranges::iter_move(--tmp);
    }

    /**
     * @brief Exchanges the elements that two reverse_iterators refer to, as
     *        their own iterators do.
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
        const reverse_iterator&        _x,
        const reverse_iterator<Other>& _y
    ) noexcept(( (is_nothrow_copy_constructible<Iter>::value)   &&
                 (is_nothrow_copy_constructible<Other>::value)  &&
                 (noexcept(ranges::iter_swap(
                               --re_std::declval<Iter&>(),
                               --re_std::declval<Other&>()))) ))
    {
        Iter  x = _x.base();
        Other y = _y.base();

        ranges::iter_swap(--x, --y);

        return;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

private:
    /**
     * @brief Passes a raw pointer through, for operator->.
     *
     * @param[in] _p  the pointer.
     * @return _p.
     */
    template<typename T>
    static RE_STD_CONSTEXPR
    T* m_to_pointer(
        T* _p
    )
    {
        return _p;
    }

    /**
     * @brief Gets a class iterator's pointer by its own operator->, for
     *        operator->.
     *
     * @param[in] _it  the iterator.
     * @return _it.operator->().
     */
    template<typename It>
    static RE_STD_CONSTEXPR_CPP14
    pointer m_to_pointer(
        It _it
    )
    {
        return _it.operator->();
    }
};

// ---- non-member relational ----

/**
 * @brief Compares the wrapped iterators of two reverse_iterators with ==.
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
    const reverse_iterator<A>& _x,
    const reverse_iterator<B>& _y
)
{
    return _x.base() == _y.base();
}

/**
 * @brief Compares the wrapped iterators of two reverse_iterators with !=.
 *
 * @param[in] _x  the left iterator.
 * @param[in] _y  the right iterator.
 * @return _x.base() != _y.base().
 */
template<typename A,
         typename B>
RE_STD_CONSTEXPR
RE_STD_INTERNAL_COMPARISON(A, !=, B)
operator!=(
    const reverse_iterator<A>& _x,
    const reverse_iterator<B>& _y
)
{
    return _x.base() != _y.base();
}

/**
 * @brief Tests whether _x comes before _y in reverse order.
 *
 * @note    The order is flipped: the reverse_iterator with the larger base
 *          comes earlier.
 *
 * @param[in] _x  the left iterator.
 * @param[in] _y  the right iterator.
 * @return _x.base() > _y.base().
 */
template<typename A,
         typename B>
RE_STD_CONSTEXPR
RE_STD_INTERNAL_COMPARISON(A, >, B)
operator<(
    const reverse_iterator<A>& _x,
    const reverse_iterator<B>& _y
)
{
    return _x.base() > _y.base();
}

/**
 * @brief Tests whether _x comes after _y in reverse order.
 *
 * @param[in] _x  the left iterator.
 * @param[in] _y  the right iterator.
 * @return _x.base() < _y.base().
 */
template<typename A,
         typename B>
RE_STD_CONSTEXPR
RE_STD_INTERNAL_COMPARISON(A, <, B)
operator>(
    const reverse_iterator<A>& _x,
    const reverse_iterator<B>& _y
)
{
    return _x.base() < _y.base();
}

/**
 * @brief Tests whether _x comes before or at _y in reverse order.
 *
 * @param[in] _x  the left iterator.
 * @param[in] _y  the right iterator.
 * @return _x.base() >= _y.base().
 */
template<typename A,
         typename B>
RE_STD_CONSTEXPR
RE_STD_INTERNAL_COMPARISON(A, >=, B)
operator<=(
    const reverse_iterator<A>& _x,
    const reverse_iterator<B>& _y
)
{
    return _x.base() >= _y.base();
}

/**
 * @brief Tests whether _x comes after or at _y in reverse order.
 *
 * @param[in] _x  the left iterator.
 * @param[in] _y  the right iterator.
 * @return _x.base() <= _y.base().
 */
template<typename A,
         typename B>
RE_STD_CONSTEXPR
RE_STD_INTERNAL_COMPARISON(A, <=, B)
operator>=(
    const reverse_iterator<A>& _x,
    const reverse_iterator<B>& _y
)
{
    return _x.base() <= _y.base();
}

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Orders two reverse_iterators by <=>, the other way round than their
 *        own iterators.
 *
 * @param[in] _x  the left iterator.
 * @param[in] _y  the right iterator.
 * @return _y.base() <=> _x.base().
 */
template<typename                     A,
         three_way_comparable_with<A> B>
constexpr
typename compare_three_way_result<A, B>::type
operator<=>(
    const reverse_iterator<A>& _x,
    const reverse_iterator<B>& _y
)
{
    return (_y.base() <=> _x.base());
}

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

// ---- non-member arithmetic ----

/**
 * @brief Returns the reverse_iterator _n further on than _r, the distance on
 *        the left.
 *
 * @param[in] _n  the distance.
 * @param[in] _r  the iterator.
 * @return reverse_iterator(_r.base() - _n).
 */
template<typename Iter>
RE_STD_CONSTEXPR
reverse_iterator<Iter>
operator+(
    typename reverse_iterator<Iter>::difference_type _n,
    const reverse_iterator<Iter>&                    _r
)
{
    return reverse_iterator<Iter>(_r.base() - _n);
}

// operator-
//   function: the distance between two reverse iterators. From C++11 their
// iterator types may differ, as std's may, and the result is whatever
// subtracting the bases gives; C++98 cannot name that type, so there both
// have one iterator type, as std's had in C++98.
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
/**
 * @brief Measures the distance from _y to _x in reverse order.
 *
 * @param[in] _x  the left iterator.
 * @param[in] _y  the right iterator.
 * @return _y.base() - _x.base().
 */
template<typename A,
         typename B>
RE_STD_CONSTEXPR
auto
operator-(
    const reverse_iterator<A>& _x,
    const reverse_iterator<B>& _y
) -> decltype(_y.base() - _x.base())
{
    return _y.base() - _x.base();
}
#else
/**
 * @brief Measures the distance from _y to _x in reverse order, both over one
 *        iterator type.
 *
 * @param[in] _x  the left iterator.
 * @param[in] _y  the right iterator.
 * @return _y.base() - _x.base().
 */
template<typename Iter>
typename reverse_iterator<Iter>::difference_type
operator-(
    const reverse_iterator<Iter>& _x,
    const reverse_iterator<Iter>& _y
)
{
    return _y.base() - _x.base();
}
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

// ---- make_reverse_iterator ----
// added in C++14 std; provided unconditionally on C++11+.

/**
 * @brief Makes a reverse_iterator over _it.
 *
 * @param[in] _it  the iterator.
 * @return reverse_iterator<Iter>(_it).
 */
template<typename Iter>
RE_STD_CONSTEXPR
reverse_iterator<Iter>
make_reverse_iterator(
    Iter _it
)
{
    return reverse_iterator<Iter>(_it);
}

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// disable_sized_sentinel_for<reverse_iterator<A>, reverse_iterator<B>>
//   constant: true, unless the iterators inside tell their distance.
template<typename A,
         typename B>
    requires (!sized_sentinel_for<A, B>)
inline constexpr bool
disable_sized_sentinel_for<reverse_iterator<A>, reverse_iterator<B> > = true;

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // re_std


#endif  // RE_STD_ITERATOR_REVERSE_ITERATOR_HPP
