/*******************************************************************************
* djinterp [re_std]                                         counted_iterator.hpp
*
* counted_iterator class header:
*   counted_iterator - an iterator that carries its own remaining length.
*
*   WHY THIS EXISTS.
*   It turns "the first n elements" into a RANGE without needing a second
* iterator.  Advancing an ordinary iterator n times to find the end is O(n)
* for a non-random-access iterator and impossible for an input iterator that
* cannot be traversed twice.  counted_iterator carries the count instead and
* reports exhaustion by comparing equal to default_sentinel.
*
*   THE COUNT RUNS DOWN, NOT UP.  count() is the number of steps REMAINING, so
* it goes down with ++ and up again with its opposite.  Reaching zero is what
* makes the iterator equal to default_sentinel.
*
*   operator- BETWEEN TWO counted_iteratorS IS REVERSED, and this is the one
* piece of the interface that reliably surprises people:
*
*       a - b   ==   b.count() - a.count()
*
*   That is not a typo in the standard.  Counts run DOWN, so the iterator that
* has advanced further has the SMALLER count; subtracting the counts in the
* obvious order would give the distance with the wrong sign.  There is a test
* for this precisely because it looks like a bug.
*
*   PRECONDITION: never advance past the count.  std leaves that undefined and
* re_std does the same rather than paying for a check on every increment; the
* whole point of the adaptor is that the bound is known, so overshooting it is
* a caller error, not a case to handle.
*
*   IT IS WHAT ITS ITERATOR IS, contiguous too, and names the tags that that one
* names.  What asks more than the iterator can do is not there: a step back for
* one that only goes forward, + for one that cannot go any distance in a step.
*
*   STD IS C++20; re_std IS C++11 - a nine-year back-port.
*
* HOW TO USE
* ----------
*   Include this header for re_std::counted_iterator, part of re_std's
* <iterator>; it needs C++11 or later:
*
*     for (auto it = re_std::counted_iterator<int*>(p, 3);
*          it != re_std::default_sentinel;
*          ++it)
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
* path:      /inc/re_std/cpp/iterator/counted_iterator.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_COUNTED_ITERATOR_HPP
#define RE_STD_ITERATOR_COUNTED_ITERATOR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // common_type, enable_if, is_...
#include "../utility/declval.hpp"          // declval
#include "../utility/move.hpp"             // move
#include "./adaptor_members.hpp"           // is_forward_iterator, ...
#include "./algorithm_requirements.hpp"    // is_indirectly_swappable
#include "./default_sentinel.hpp"          // default_sentinel_t
#include "./iter_difference_t.hpp"         // iter_difference_t
#include "./iter_move.hpp"                 // ranges::iter_move
#include "./iter_swap.hpp"                 // ranges::iter_swap
#include "./iter_value_t.hpp"              // iter_value_t
#include "./iterator_traits.hpp"           // iterator_traits
#include "./std_iterator_tags.hpp"         // std_tag_of

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    #include "../compare/strong_ordering.hpp"         // strong_ordering
    #include "../concepts/default_initializable.hpp"  // the concept
    #include "../memory/to_address.hpp"               // to_address
#endif


namespace re_std
{

namespace internal
{

    // counted_value
    //   struct: a counted_iterator's value_type, where its iterator is read
    // through: none here.
    template<typename Iter,
             bool     IsRead = is_indirectly_readable<Iter>::value>
    struct counted_value
    {};

    // counted_value<Iter, true>
    //   struct: that.
    template<typename Iter>
    struct counted_value<Iter, true>
    {
        // value_type
        //   type: iter_value_t<Iter>.
        typedef iter_value_t<Iter> value_type;
    };

    // counted_concept
    //   struct: its iterator_concept, where the iterator names one: none here.
    template<typename Iter,
             typename = void>
    struct counted_concept
    {};

    // counted_concept<Iter, void_t<...>>
    //   struct: that.
    template<typename Iter>
    struct counted_concept<Iter, void_t<typename Iter::iterator_concept> >
    {
        // iterator_concept
        //   type: Iter::iterator_concept.
        typedef typename Iter::iterator_concept iterator_concept;
    };

    // counted_category
    //   struct: its iterator_category, where the iterator names one: none here.
    template<typename Iter,
             typename = void>
    struct counted_category
    {};

    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        // counted_category<Iter, void_t<...>>
        //   struct: that.
        template<typename Iter>
        struct counted_category<
            Iter,
            void_t<typename Iter::iterator_category> >
        {
            // iterator_category
            //   type: Iter::iterator_category.
            typedef typename Iter::iterator_category iterator_category;
        };
    #else
        // counted_category<Iter, void_t<...>>
        //   struct: that, and the two members besides without which there are
        // no iterator_traits below C++20.
        template<typename Iter>
        struct counted_category<
            Iter,
            void_t<typename iterator_traits<Iter>::iterator_category> >
        {
            // iterator_category
            //   type: std's tag for that of Iter's traits.
            typedef typename std_tag_of<
                typename iterator_traits<Iter>::iterator_category
            >::type iterator_category;

            // pointer
            //   type: that of Iter's traits.
            typedef typename iterator_traits<Iter>::pointer pointer;

            // reference
            //   type: that of Iter's traits.
            typedef typename iterator_traits<Iter>::reference reference;
        };
    #endif

    // have_common_type
    //   trait: whether two types have a common one: not here.
    template<typename TypeA,
             typename TypeB,
             typename = void>
    struct have_common_type
        : false_type
    {};

    // have_common_type<TypeA, TypeB, void_t<...>>
    //   trait: true.
    template<typename TypeA,
             typename TypeB>
    struct have_common_type<TypeA,
                            TypeB,
                            void_t<typename common_type<TypeA, TypeB>::type> >
        : true_type
    {};

}  // internal

// counted_iterator
//   class: an iterator paired with the number of steps remaining.
template<typename Iter>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires input_or_output_iterator<Iter>
#endif
class counted_iterator
    : public internal::counted_value<Iter>,
      public internal::counted_concept<Iter>,
      public internal::counted_category<Iter>
{
    Iter                    m_current;
    iter_difference_t<Iter> m_length;

    template<typename Other>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
        requires input_or_output_iterator<Other>
#endif
    friend class counted_iterator;

public:
    // iterator_type
    //   type: Iter, the iterator adapted.
    typedef Iter iterator_type;

    // difference_type
    //   type: Iter's difference type.
    typedef iter_difference_t<Iter> difference_type;

    /**
     * @brief Makes a counted_iterator at a value-initialized iterator, with no
     *        steps left.
     */
    RE_STD_CONSTEXPR
    counted_iterator()
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
        requires default_initializable<Iter>
#endif
        : m_current(),
          m_length(0)
    {}

    /**
     * @brief Makes a counted_iterator at _it with _n steps left.
     *
     * @param[in] _it  the iterator.
     * @param[in] _n   the steps left.
     * @pre    _n is not negative.
     */
    RE_STD_CONSTEXPR
    counted_iterator(
        Iter            _it,
        difference_type _n
    )
        : m_current(re_std::move(_it)),
          m_length(_n)
    {}

    /**
     * @brief Converts a counted_iterator over a convertible iterator.
     *
     * @param[in] _other  the other counted_iterator.
     */
    template<typename Other,
             typename = typename enable_if<
                 internal::converts_from<Iter, Other>::value>::type>
    RE_STD_CONSTEXPR
    counted_iterator(
        const counted_iterator<Other>& _other
    )
        : m_current(_other.m_current),
          m_length(_other.m_length)
    {}

    /**
     * @brief Assigns from a counted_iterator over an iterator that can be
     *        assigned.
     *
     * @param[in] _other  the other counted_iterator.
     * @return *this.
     */
    template<typename Other,
             typename = typename enable_if<
                 ( (!is_same<Other, Iter>::value) &&
                   (is_assignable<Iter&, const Other&>::value) )>::type>
    RE_STD_CONSTEXPR_CPP14
    counted_iterator& operator=(
        const counted_iterator<Other>& _other
    )
    {
        m_current = _other.m_current;
        m_length  = _other.m_length;

        return *this;
    }

    /**
     * @brief Returns the wrapped iterator.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    const Iter& base() const& noexcept
    {
        return m_current;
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
        return re_std::move(m_current);
    }

    /**
     * @brief Returns the steps left.
     *
     * @return the count.
     */
    RE_STD_CONSTEXPR
    difference_type count() const noexcept
    {
        return m_length;
    }

    /**
     * @brief Dereferences the wrapped iterator.
     *
     * @pre    count() is greater than 0.
     * @return *base().
     */
    template<typename It = Iter>
    RE_STD_CONSTEXPR_CPP14
    auto operator*()
        -> decltype(*re_std::declval<It&>())
    {
        return *m_current;
    }

    /**
     * @brief Dereferences the wrapped iterator, through a const one.
     *
     * @pre    count() is greater than 0.
     * @return *base().
     */
    template<typename It = Iter>
    RE_STD_CONSTEXPR
    auto operator*() const
        -> decltype(*re_std::declval<const It&>())
    {
        return *m_current;
    }

    /**
     * @brief Returns a pointer to the element, for member access.
     *
     * @note    std has it for a contiguous iterator, by to_address; here any
     *          iterator that has a -> gives its own as well, as below C++20 no
     *          class can be known for a contiguous one.
     *
     * @return the pointer.
     */
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    constexpr
    auto operator->() const noexcept
        requires contiguous_iterator<Iter>
    {
        return re_std::to_address(m_current);
    }
#else
    template<typename It = Iter,
             typename = typename enable_if<
                 internal::has_arrow<It>::value>::type>
    RE_STD_CONSTEXPR
    typename iterator_traits<It>::pointer operator->() const
    {
        return m_to_pointer(m_current);
    }
#endif

    /**
     * @brief Steps forward: one step fewer left.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    counted_iterator& operator++()
    {
        ++m_current;
        --m_length;

        return *this;
    }

    /**
     * @brief Steps forward (postfix), of an iterator that may go the same way
     *        again.
     *
     * @return the iterator before.
     */
    template<typename It = Iter,
             typename enable_if<internal::is_forward_iterator<It>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    counted_iterator operator++(
        int
    )
    {
        counted_iterator tmp = *this;
        ++*this;

        return tmp;
    }

    /**
     * @brief Steps forward (postfix), of one that may not. Where the step
     *        throws, none is counted.
     *
     * @return what base()++ gives.
     */
    template<typename It = Iter,
             typename enable_if<!internal::is_forward_iterator<It>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR_CPP20
    auto operator++(
        int
    ) -> decltype(re_std::declval<It&>()++)
    {
        --m_length;

#if RE_STD_HAS_EXCEPTIONS
        try
        {
            return m_current++;
        }
        catch (...)
        {
            ++m_length;
            throw;
        }
#else
        return m_current++;
#endif
    }

    /**
     * @brief Steps back: one step more left.
     *
     * @return *this.
     */
    template<typename It = Iter,
             typename = typename enable_if<
                 internal::is_bidirectional_iterator<It>::value>::type>
    RE_STD_CONSTEXPR_CPP14
    counted_iterator& operator--()
    {
        --m_current;
        ++m_length;

        return *this;
    }

    /**
     * @brief Steps back (postfix).
     *
     * @return the iterator before.
     */
    template<typename It = Iter,
             typename = typename enable_if<
                 internal::is_bidirectional_iterator<It>::value>::type>
    RE_STD_CONSTEXPR_CPP14
    counted_iterator operator--(
        int
    )
    {
        counted_iterator tmp = *this;
        --*this;

        return tmp;
    }

    /**
     * @brief Returns the counted_iterator _n ahead.
     *
     * @param[in] _n  the distance.
     * @return the new iterator, with _n fewer steps left.
     */
    template<typename It = Iter,
             typename = typename enable_if<
                 internal::is_random_access_iterator<It>::value>::type>
    RE_STD_CONSTEXPR
    counted_iterator operator+(
        difference_type _n
    ) const
    {
        return counted_iterator(m_current + _n,
                                static_cast<difference_type>(m_length - _n));
    }

    /**
     * @brief Moves forward by _n.
     *
     * @param[in] _n  the distance.
     * @return *this.
     */
    template<typename It = Iter,
             typename = typename enable_if<
                 internal::is_random_access_iterator<It>::value>::type>
    RE_STD_CONSTEXPR_CPP14
    counted_iterator& operator+=(
        difference_type _n
    )
    {
        m_current += _n;
        m_length  -= _n;

        return *this;
    }

    /**
     * @brief Returns the counted_iterator _n back.
     *
     * @param[in] _n  the distance.
     * @return the new iterator, with _n more steps left.
     */
    template<typename It = Iter,
             typename = typename enable_if<
                 internal::is_random_access_iterator<It>::value>::type>
    RE_STD_CONSTEXPR
    counted_iterator operator-(
        difference_type _n
    ) const
    {
        return counted_iterator(m_current - _n,
                                static_cast<difference_type>(m_length + _n));
    }

    /**
     * @brief Moves back by _n.
     *
     * @param[in] _n  the distance.
     * @return *this.
     */
    template<typename It = Iter,
             typename = typename enable_if<
                 internal::is_random_access_iterator<It>::value>::type>
    RE_STD_CONSTEXPR_CPP14
    counted_iterator& operator-=(
        difference_type _n
    )
    {
        m_current -= _n;
        m_length  += _n;

        return *this;
    }

    /**
     * @brief Returns the element _n ahead.
     *
     * @param[in] _n  the distance.
     * @pre    _n is less than count().
     * @return base()[_n].
     */
    template<typename It = Iter,
             typename = typename enable_if<
                 internal::is_random_access_iterator<It>::value>::type>
    RE_STD_CONSTEXPR
    auto operator[](
        difference_type _n
    ) const -> decltype(re_std::declval<const It&>()[_n])
    {
        return m_current[_n];
    }

    // ---- for the algorithms of ranges ----

    /**
     * @brief Moves from the element that a counted_iterator refers to, as its
     *        own iterator does.
     *
     * @param[in] _it  the counted_iterator.
     * @pre    _it.count() is greater than 0.
     * @return what ranges::iter_move gives for _it.base().
     */
    template<typename It = Iter,
             typename = typename enable_if<
                 internal::is_input_iterator<It>::value>::type>
    friend RE_STD_CONSTEXPR
    iter_rvalue_reference_t<It>
    iter_move(
        const counted_iterator& _it
    ) noexcept(noexcept(ranges::iter_move(re_std::declval<const It&>())))
    {
        return ranges::iter_move(_it.m_current);
    }

    /**
     * @brief Exchanges the elements that two counted_iterators refer to, as
     *        their own iterators do.
     *
     * @param[in] _x  the first.
     * @param[in] _y  the second.
     * @pre    Both have steps left.
     */
    template<typename Other,
             typename = typename enable_if<
                 internal::is_indirectly_swappable<Other,
                                                   Iter>::value>::type>
    friend RE_STD_CONSTEXPR_CPP14
    void
    iter_swap(
        const counted_iterator&        _x,
        const counted_iterator<Other>& _y
    ) noexcept(noexcept(ranges::iter_swap(re_std::declval<const Iter&>(),
                                          re_std::declval<const Other&>())))
    {
        ranges::iter_swap(_x.m_current, _y.base());

        return;
    }

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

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
    static RE_STD_CONSTEXPR
    auto m_to_pointer(
        const It& _it
    ) -> decltype(_it.operator->())
    {
        return _it.operator->();
    }

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER
};

/**
 * @brief Returns the counted_iterator _n ahead of _it, the distance on the
 *        left.
 *
 * @param[in] _n   the distance.
 * @param[in] _it  the iterator.
 * @return _it + _n.
 */
template<typename Iter>
RE_STD_CONSTEXPR
typename enable_if<internal::is_random_access_iterator<Iter>::value,
                   counted_iterator<Iter> >::type
operator+(
    iter_difference_t<Iter>       _n,
    const counted_iterator<Iter>& _it
)
{
    return _it + _n;
}

/**
 * @brief Measures the distance between two counted_iterators.
 *
 * @note    By their counts, which run down: the header says why the operands
 *          come out reversed.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _b.count() - _a.count().
 */
template<typename IterA,
         typename IterB>
RE_STD_CONSTEXPR
typename enable_if<internal::have_common_type<IterA, IterB>::value,
                   iter_difference_t<IterB> >::type
operator-(
    const counted_iterator<IterA>& _a,
    const counted_iterator<IterB>& _b
)
{
    return static_cast<iter_difference_t<IterB> >(_b.count() - _a.count());
}

/**
 * @brief Measures the distance from the end to a counted_iterator.
 *
 * @param[in] _it  the iterator.
 * @return the steps left, negated.
 */
template<typename Iter>
RE_STD_CONSTEXPR
iter_difference_t<Iter>
operator-(
    const counted_iterator<Iter>& _it,
    default_sentinel_t
) noexcept
{
    return static_cast<iter_difference_t<Iter> >(-_it.count());
}

/**
 * @brief Measures the distance from a counted_iterator to the end.
 *
 * @param[in] _it  the iterator.
 * @return the steps left.
 */
template<typename Iter>
RE_STD_CONSTEXPR
iter_difference_t<Iter>
operator-(
    default_sentinel_t,
    const counted_iterator<Iter>& _it
) noexcept
{
    return _it.count();
}

/**
 * @brief Compares two counted_iterators into one sequence.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return true when as many steps are left to both.
 */
template<typename IterA,
         typename IterB>
RE_STD_CONSTEXPR
typename enable_if<internal::have_common_type<IterA, IterB>::value,
                   bool>::type
operator==(
    const counted_iterator<IterA>& _a,
    const counted_iterator<IterB>& _b
)
{
    return (_a.count() == _b.count());
}

/**
 * @brief Tells whether a counted_iterator has got to the end.
 *
 * @param[in] _it  the iterator.
 * @return true when no step is left.
 */
template<typename Iter>
RE_STD_CONSTEXPR
bool
operator==(
    const counted_iterator<Iter>& _it,
    default_sentinel_t
) noexcept
{
    return (_it.count() == 0);
}

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Orders two counted_iterators into one sequence.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return less, where more steps are left to _a.
 */
template<typename IterA,
         typename IterB>
    requires (internal::have_common_type<IterA, IterB>::value)
constexpr
strong_ordering
operator<=>(
    const counted_iterator<IterA>& _a,
    const counted_iterator<IterB>& _b
)
{
    return (_b.count() <=> _a.count());
}

#else

/**
 * @brief Tells whether a counted_iterator has got to the end, which stands on
 *        the left.
 *
 * @param[in] _it  the iterator.
 * @return (_it.count() == 0).
 */
template<typename Iter>
RE_STD_CONSTEXPR
bool
operator==(
    default_sentinel_t,
    const counted_iterator<Iter>& _it
) noexcept
{
    return (_it.count() == 0);
}

/**
 * @brief Tells whether a counted_iterator has steps left.
 *
 * @param[in] _it  the iterator.
 * @return (_it.count() != 0).
 */
template<typename Iter>
RE_STD_CONSTEXPR
bool
operator!=(
    const counted_iterator<Iter>& _it,
    default_sentinel_t
) noexcept
{
    return (_it.count() != 0);
}

/**
 * @brief Tells whether a counted_iterator has steps left, the end on the left.
 *
 * @param[in] _it  the iterator.
 * @return (_it.count() != 0).
 */
template<typename Iter>
RE_STD_CONSTEXPR
bool
operator!=(
    default_sentinel_t,
    const counted_iterator<Iter>& _it
) noexcept
{
    return (_it.count() != 0);
}

/**
 * @brief Compares two counted_iterators into one sequence with !=.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return (_b.count() != _a.count()).
 */
template<typename IterA,
         typename IterB>
RE_STD_CONSTEXPR
typename enable_if<internal::have_common_type<IterA, IterB>::value,
                   bool>::type
operator!=(
    const counted_iterator<IterA>& _a,
    const counted_iterator<IterB>& _b
) noexcept
{
    return (_b.count() != _a.count());
}

/**
 * @brief Compares two counted_iterators into one sequence with <.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return (_b.count() < _a.count()).
 */
template<typename IterA,
         typename IterB>
RE_STD_CONSTEXPR
typename enable_if<internal::have_common_type<IterA, IterB>::value,
                   bool>::type
operator<(
    const counted_iterator<IterA>& _a,
    const counted_iterator<IterB>& _b
) noexcept
{
    return (_b.count() < _a.count());
}

/**
 * @brief Compares two counted_iterators into one sequence with >.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return (_b.count() > _a.count()).
 */
template<typename IterA,
         typename IterB>
RE_STD_CONSTEXPR
typename enable_if<internal::have_common_type<IterA, IterB>::value,
                   bool>::type
operator>(
    const counted_iterator<IterA>& _a,
    const counted_iterator<IterB>& _b
) noexcept
{
    return (_b.count() > _a.count());
}

/**
 * @brief Compares two counted_iterators into one sequence with <=.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return (_b.count() <= _a.count()).
 */
template<typename IterA,
         typename IterB>
RE_STD_CONSTEXPR
typename enable_if<internal::have_common_type<IterA, IterB>::value,
                   bool>::type
operator<=(
    const counted_iterator<IterA>& _a,
    const counted_iterator<IterB>& _b
) noexcept
{
    return (_b.count() <= _a.count());
}

/**
 * @brief Compares two counted_iterators into one sequence with >=.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return (_b.count() >= _a.count()).
 */
template<typename IterA,
         typename IterB>
RE_STD_CONSTEXPR
typename enable_if<internal::have_common_type<IterA, IterB>::value,
                   bool>::type
operator>=(
    const counted_iterator<IterA>& _a,
    const counted_iterator<IterB>& _b
) noexcept
{
    return (_b.count() >= _a.count());
}

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// iterator_traits<counted_iterator<Iter>>
//   trait: the iterator's own, where it has some; so a counted pointer is
// contiguous.
template<input_iterator Iter>
    requires (!internal::has_general_traits<Iter>::value)
struct iterator_traits<counted_iterator<Iter> >
    : iterator_traits<Iter>
{};

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // re_std

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

namespace std
{

    // iterator_traits<re_std::counted_iterator<Iter>>
    //   trait: the same for std's algorithms.
    template<re_std::input_iterator Iter>
        requires (!re_std::internal::has_general_traits<Iter>::value)
    struct iterator_traits<re_std::counted_iterator<Iter> >
        : iterator_traits<Iter>
    {};

}  // std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_COUNTED_ITERATOR_HPP
