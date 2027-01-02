/*******************************************************************************
* djinterp [re_std]                                     basic_const_iterator.hpp
*
* basic_const_iterator header:
*   basic_const_iterator<I> wraps an iterator I and presents what it refers to
* as const. With it, iter_const_reference_t, the type that its * gives;
* const_iterator and const_sentinel, the constant forms of an iterator and of a
* sentinel, which are the types themselves where those are constant already;
* and make_const_iterator and make_const_sentinel, which make them.
*
*   REFERENCE-TYPE MAPPING, by the common reference of const value&& and what *
* gives:
*   - Underlying *it is T&        -> basic_const_iterator's *it is T const&
*   - Underlying *it is T&&       -> basic_const_iterator's *it is T const&&
*   - Underlying *it is T (prvalue, e.g. proxy iterator)
*                                 -> basic_const_iterator's *it is T
*     (prvalues are already immutable; the wrapper is a no-op cast)
*
*   It is what its iterator is, contiguous too, converts to that iterator's own
* constant form where there is one, and is compared and subtracted with the
* iterator itself as well.
*
*   std's are C++23's; these are there from C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::basic_const_iterator and the others, part of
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
* path:      /inc/re_std/cpp/iterator/basic_const_iterator.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ITERATOR_BASIC_CONST_ITERATOR_HPP
#define RE_STD_ITERATOR_BASIC_CONST_ITERATOR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../concepts/concept_traits.hpp"  // is_semiregular
#include "../memory/addressof.hpp"         // addressof
#include "../memory/to_address.hpp"        // to_address
#include "../type_traits/type_traits.hpp"  // common_reference, common_type,
                                           // conjunction, enable_if, is_...
#include "../utility/declval.hpp"   // declval
#include "../utility/move.hpp"      // move
#include "./adaptor_members.hpp"    // adapted_category
#include "./iter_difference_t.hpp"  // iter_difference_t
#include "./iter_move.hpp"          // ranges::iter_move
#include "./iter_reference_t.hpp"   // iter_reference_t
#include "./iter_value_t.hpp"       // iter_value_t
#include "./iterator_checks.hpp"    // is_input_iterator, ...

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    #include "../compare/three_way_comparable.hpp"       // the concept
    #include "../compare/three_way_comparable_with.hpp"  // the concept
    #include "../concepts/default_initializable.hpp"     // the concept
    #include "../concepts/totally_ordered_with.hpp"      // the concept
#endif


namespace re_std
{


//==============================================================================
// 1.  ITER_CONST_REFERENCE_T HELPER
//==============================================================================

// iter_const_reference
//   trait: the const-projected reference type yielded by dereferencing a
// basic_const_iterator<I>.
template<typename I>
struct iter_const_reference
{
    // type
    //   type: what I's * gives, made const.
    typedef typename common_reference<const iter_value_t<I>&&,
                                      iter_reference_t<I> >::type type;
};

// iter_const_reference_t<I>
//   alias: the same.
template<typename I>
using iter_const_reference_t =
    typename common_reference<const iter_value_t<I>&&,
                              iter_reference_t<I> >::type;

// forward declarations
template<typename I>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires input_iterator<I>
#endif
class basic_const_iterator;  // 2 below

namespace internal
{

    // iter_const_rvalue_reference_t
    //   type: what a basic_const_iterator's iter_move gives.
    template<typename I>
    using iter_const_rvalue_reference_t =
        typename common_reference<const iter_value_t<I>&&,
                                  iter_rvalue_reference_t<I> >::type;

    // gives_constants
    //   trait: whether what an iterator's * gives is constant already: not
    // here, of what is no iterator.
    template<typename I,
             bool     IsInput = is_input_iterator<I>::value>
    struct gives_constants
        : false_type
    {};

    // gives_constants<I, true>
    //   trait: that.
    template<typename I>
    struct gives_constants<I, true>
        : is_same<iter_const_reference_t<I>, iter_reference_t<I> >
    {};

    // is_basic_const
    //   trait: whether a type is a basic_const_iterator: not here.
    template<typename Type>
    struct is_basic_const
        : false_type
    {};

    // is_basic_const<basic_const_iterator<I>>
    //   trait: true.
    template<typename I>
    struct is_basic_const<basic_const_iterator<I> >
        : true_type
    {};

    // is_ordered_with
    //   trait: whether an iterator of random access has an order with an Other
    // that is no basic_const_iterator: not here. Asked below C++20.
    template<typename Iter,
             typename Other,
             typename = void>
    struct is_ordered_with
        : false_type
    {};

    // is_ordered_with<Iter, Other, enable_if<...>>
    //   trait: true.
    template<typename Iter,
             typename Other>
    struct is_ordered_with<
        Iter,
        Other,
        typename enable_if<
            conjunction<negation<is_basic_const<Other> >,
                        is_random_access_iterator<Iter>,
                        is_sentinel_for<Other, Iter>,
                        is_random_access_iterator<Other> >::value,
            void_t<decltype(re_std::declval<const Iter&>() <
                            re_std::declval<const Other&>())> >::type>
        : true_type
    {};

    // becomes_constant
    //   trait: whether an iterator converts to a constant one that is no
    // basic_const_iterator. Of one that is, nothing more may be asked: the
    // answer would depend on itself.
    template<typename From,
             typename Constant,
             bool     IsBasic = is_basic_const<Constant>::value>
    struct becomes_constant
        : false_type
    {};

    // becomes_constant<From, Constant, false>
    //   trait: that.
    template<typename From,
             typename Constant>
    struct becomes_constant<From, Constant, false>
        : conjunction<gives_constants<Constant>,
                      is_convertible<From, Constant> >
    {};

    // const_iterator_of
    //   trait: an iterator's constant form: itself, if it is one.
    template<typename I,
             bool     IsConstant = gives_constants<I>::value>
    struct const_iterator_of
    {
        // type
        //   type: I.
        typedef I type;
    };

    // const_iterator_of<I, false>
    //   trait: or a basic_const_iterator of it.
    template<typename I>
    struct const_iterator_of<I, false>
    {
        // type
        //   type: basic_const_iterator<I>.
        typedef basic_const_iterator<I> type;
    };

    // const_sentinel_of
    //   trait: a sentinel's constant form: itself.
    template<typename S,
             bool     IsInput = is_input_iterator<S>::value>
    struct const_sentinel_of
    {
        // type
        //   type: S.
        typedef S type;
    };

    // const_sentinel_of<S, true>
    //   trait: that of the iterator that it is.
    template<typename S>
    struct const_sentinel_of<S, true>
        : const_iterator_of<S>
    {};

    // const_concept_tag
    //   trait: std's tag of the strongest concept that an iterator models,
    // contiguous too.
    template<typename I>
    struct const_concept_tag
        : conditional<is_contiguous_iterator<I>::value,
                      std_contiguous_tag,
                      typename concept_tag_of<I>::type>
    {};

    // address_given
    //   function: where the element of an iterator is, without asking for the
    // element where it lies beside others: there may be none.
    template<typename I>
    RE_STD_CONSTEXPR
    const iter_value_t<I>*
    address_given(
        const I& _at,
        true_type
    )
    {
        return re_std::to_address(_at);
    }

    template<typename I>
    RE_STD_CONSTEXPR
    const iter_value_t<I>*
    address_given(
        const I& _at,
        false_type
    )
    {
        return re_std::addressof(*_at);
    }

    // const_old_category
    //   struct: a basic_const_iterator's iterator_category, where its iterator
    // may go the same way again, and has one: none here.
    template<typename I,
             bool     IsForward = is_forward_iterator<I>::value>
    struct const_old_category
    {};

    // const_old_category<I, true>
    //   struct: that.
    template<typename I>
    struct const_old_category<I, true>
        : adapted_category<I>
    {};

}  // internal

// const_iterator
//   type: an iterator's constant form.
template<typename I>
using const_iterator = typename internal::const_iterator_of<I>::type;

// const_sentinel
//   type: a sentinel's constant form.
template<typename S>
using const_sentinel = typename internal::const_sentinel_of<S>::type;


//==============================================================================
// 2.  BASIC_CONST_ITERATOR
//==============================================================================

// basic_const_iterator<Iter>
//   class: wraps Iter and exposes what it refers to as const. All other
// operations delegate to the underlying iterator.
template<typename Iter>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires input_iterator<Iter>
#endif
class basic_const_iterator
    : public internal::const_old_category<Iter>
{
public:
    // iterator_concept
    //   type: std's tag of the strongest concept that Iter models.
    typedef typename internal::const_concept_tag<Iter>::type iterator_concept;

    // value_type
    //   type: Iter's value type.
    typedef iter_value_t<Iter> value_type;

    // difference_type
    //   type: Iter's difference type.
    typedef iter_difference_t<Iter> difference_type;

    // reference
    //   type: what Iter's * gives, made const.
    typedef iter_const_reference_t<Iter> reference;

    // pointer
    //   type: that of ->, or void, where what * gives is no reference to a
    // value.
    typedef typename conditional<
        ( (is_lvalue_reference<iter_reference_t<Iter> >::value) &&
          (is_same<typename remove_cvref<iter_reference_t<Iter> >::type,
                   iter_value_t<Iter> >::value) ),
        const iter_value_t<Iter>*,
        void>::type pointer;

private:
    // rvalue_reference
    //   type: what iter_move gives.
    typedef internal::iter_const_rvalue_reference_t<Iter> rvalue_reference;

    Iter m_it;

public:
    // ---- ctors -------------------------------------------------------

    /**
     * @brief Makes an iterator wrapping a value-initialized Iter.
     */
    RE_STD_CONSTEXPR
    basic_const_iterator()
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
        requires default_initializable<Iter>
#endif
        : m_it()
    {}

    /**
     * @brief Makes an iterator wrapping _it, giving const access through it.
     *
     * @param[in] _it  the iterator.
     */
    RE_STD_CONSTEXPR
    basic_const_iterator(
        Iter _it
    )
        : m_it(re_std::move(_it))
    {}

    /**
     * @brief Converts one that wraps a convertible iterator.
     *
     * @param[in] _other  that one.
     */
    template<typename Other,
             typename = typename enable_if<
                 conjunction<negation<is_same<Other, Iter> >,
                             is_convertible<Other, Iter> >::value>::type>
    RE_STD_CONSTEXPR
    basic_const_iterator(
        basic_const_iterator<Other> _other
    )
        : m_it(re_std::move(_other).base())
    {}

    /**
     * @brief Wraps what converts to an Iter.
     *
     * @param[in] _other  that, forwarded.
     */
    template<typename Other,
             typename Bare = typename remove_cvref<Other>::type,
             typename = typename enable_if<
                 conjunction<negation<is_same<Bare, Iter> >,
                             negation<internal::is_basic_const<Bare> >,
                             is_convertible<Other, Iter> >::value>::type>
    RE_STD_CONSTEXPR
    basic_const_iterator(
        Other&& _other
    )
        : m_it(static_cast<Other&&>(_other))
    {}

    // ---- base accessor -----------------------------------------------

    /**
     * @brief Returns the wrapped iterator.
     *
     * @return a const reference to it.
     */
    RE_STD_CONSTEXPR
    const Iter& base() const& noexcept
    {
        return m_it;
    }

    /**
     * @brief Gives up the wrapped iterator.
     *
     * @return it, moved from here.
     */
    RE_STD_CONSTEXPR_CPP14
    Iter base()          &&
    {
        return re_std::move(m_it);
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

    /**
     * @brief Returns the address of the element, for member access, where * of
     *        the wrapped iterator refers to one.
     *
     * @return a pointer to a const element.
     */
    template<typename It = Iter,
             typename = typename enable_if<
                 ( (is_lvalue_reference<iter_reference_t<It> >::value) &&
                   (is_same<typename remove_cvref<
                                iter_reference_t<It> >::type,
                            iter_value_t<It> >::value) )>::type>
    RE_STD_CONSTEXPR
    const iter_value_t<It>* operator->() const
    {
        return internal::address_given(
            m_it,
            integral_constant<bool,
                              internal::is_contiguous_iterator<It>::value>());
    }

    // ---- forward / bidirectional ops ---------------------------------

    /**
     * @brief Steps forward.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    basic_const_iterator& operator++()
    {
        ++m_it;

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
    basic_const_iterator operator++(
        int
    )
    {
        basic_const_iterator tmp = *this;
        ++m_it;

        return tmp;
    }

    /**
     * @brief Steps forward (postfix), of one that may not.
     */
    template<typename It = Iter,
             typename enable_if<!internal::is_forward_iterator<It>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    void operator++(
        int
    )
    {
        ++m_it;

        return;
    }

    /**
     * @brief Steps back.
     *
     * @return *this.
     */
    template<typename It = Iter,
             typename = typename enable_if<
                 internal::is_bidirectional_iterator<It>::value>::type>
    RE_STD_CONSTEXPR_CPP14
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
    template<typename It = Iter,
             typename = typename enable_if<
                 internal::is_bidirectional_iterator<It>::value>::type>
    RE_STD_CONSTEXPR_CPP14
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
    template<typename It = Iter,
             typename = typename enable_if<
                 internal::is_random_access_iterator<It>::value>::type>
    RE_STD_CONSTEXPR_CPP14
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
    template<typename It = Iter,
             typename = typename enable_if<
                 internal::is_random_access_iterator<It>::value>::type>
    RE_STD_CONSTEXPR_CPP14
    basic_const_iterator& operator-=(
        difference_type _n
    )
    {
        m_it -= _n;

        return *this;
    }

    /**
     * @brief Returns the element _n ahead, as a const reference.
     *
     * @param[in] _n  the distance.
     * @return static_cast<reference>(base()[_n]).
     */
    template<typename It = Iter,
             typename = typename enable_if<
                 internal::is_random_access_iterator<It>::value>::type>
    RE_STD_CONSTEXPR
    reference operator[](
        difference_type _n
    ) const
    {
        return static_cast<reference>(m_it[_n]);
    }

    // ---- to the iterator's own constant form ------------------------

    /**
     * @brief Converts to a constant iterator that Iter itself converts to, as a
     *        container's iterator does to its const_iterator.
     *
     * @return that iterator.
     */
    template<typename Constant,
             typename = typename enable_if<
                 internal::becomes_constant<const Iter&,
                                            Constant>::value>::type>
    RE_STD_CONSTEXPR
    operator Constant() const&
    {
        return m_it;
    }

    /**
     * @brief The same, giving up the wrapped iterator.
     *
     * @return that iterator.
     */
    template<typename Constant,
             typename = typename enable_if<
                 internal::becomes_constant<Iter, Constant>::value>::type>
    RE_STD_CONSTEXPR_CPP14
    operator Constant()  &&
    {
        return re_std::move(m_it);
    }

    // ---- for the algorithms of ranges -------------------------------

    /**
     * @brief Moves from the element that a basic_const_iterator refers to: a
     *        const one, so that it is copied after all.
     *
     * @param[in] _it  the iterator.
     * @return what ranges::iter_move gives for _it.base(), made const.
     */
    friend RE_STD_CONSTEXPR
    rvalue_reference
    iter_move(
        const basic_const_iterator& _it
    ) noexcept(noexcept(static_cast<rvalue_reference>(
                            ranges::iter_move(re_std::declval<const Iter&>()))))
    {
        return static_cast<rvalue_reference>(ranges::iter_move(_it.m_it));
    }
};


//==============================================================================
// 3.  COMPARISONS AND ARITHMETIC
//==============================================================================

/**
 * @brief Compares the wrapped iterators of two basic_const_iterators with ==.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a.base() == _b.base().
 */
template<typename IterA,
         typename IterB>
RE_STD_CONSTEXPR
typename enable_if<internal::is_sentinel_for<IterB, IterA>::value, bool>::type
operator==(
    const basic_const_iterator<IterA>& _a,
    const basic_const_iterator<IterB>& _b
)
{
    return bool(_a.base() == _b.base());
}

/**
 * @brief Compares a basic_const_iterator with a sentinel of its iterator's, the
 *        iterator itself for one.
 *
 * @param[in] _it    the iterator.
 * @param[in] _sent  the sentinel.
 * @return _it.base() == _sent.
 */
template<typename Iter,
         typename Sent>
RE_STD_CONSTEXPR
typename enable_if<
    conjunction<negation<internal::is_basic_const<Sent> >,
                internal::is_sentinel_for<Sent, Iter> >::value,
    bool>::type
operator==(
    const basic_const_iterator<Iter>& _it,
    const Sent&                       _sent
)
{
    return bool(_it.base() == _sent);
}

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Compares the wrapped iterators of two basic_const_iterators with <.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a.base() < _b.base().
 */
template<random_access_iterator Iter>
constexpr
bool
operator<(
    const basic_const_iterator<Iter>& _a,
    const basic_const_iterator<Iter>& _b
)
{
    return bool(_a.base() < _b.base());
}

/**
 * @brief Compares a basic_const_iterator with another iterator with <.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a.base() < _b.
 */
template<random_access_iterator Iter,
         typename               Other>
    requires (    (!internal::is_basic_const<Other>::value)
               && totally_ordered_with<Iter, Other> )
constexpr
bool
operator<(
    const basic_const_iterator<Iter>& _a,
    const Other&                      _b
)
{
    return bool(_a.base() < _b);
}

/**
 * @brief Compares another iterator with a basic_const_iterator with <.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a < _b.base().
 */
template<random_access_iterator Iter,
         typename               Other>
    requires (    (!internal::is_basic_const<Other>::value)
               && totally_ordered_with<Iter, Other> )
constexpr
bool
operator<(
    const Other&                      _a,
    const basic_const_iterator<Iter>& _b
)
{
    return bool(_a < _b.base());
}

/**
 * @brief Compares the wrapped iterators of two basic_const_iterators with >.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a.base() > _b.base().
 */
template<random_access_iterator Iter>
constexpr
bool
operator>(
    const basic_const_iterator<Iter>& _a,
    const basic_const_iterator<Iter>& _b
)
{
    return bool(_a.base() > _b.base());
}

/**
 * @brief Compares a basic_const_iterator with another iterator with >.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a.base() > _b.
 */
template<random_access_iterator Iter,
         typename               Other>
    requires (    (!internal::is_basic_const<Other>::value)
               && totally_ordered_with<Iter, Other> )
constexpr
bool
operator>(
    const basic_const_iterator<Iter>& _a,
    const Other&                      _b
)
{
    return bool(_a.base() > _b);
}

/**
 * @brief Compares another iterator with a basic_const_iterator with >.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a > _b.base().
 */
template<random_access_iterator Iter,
         typename               Other>
    requires (    (!internal::is_basic_const<Other>::value)
               && totally_ordered_with<Iter, Other> )
constexpr
bool
operator>(
    const Other&                      _a,
    const basic_const_iterator<Iter>& _b
)
{
    return bool(_a > _b.base());
}

/**
 * @brief Compares the wrapped iterators of two basic_const_iterators with <=.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a.base() <= _b.base().
 */
template<random_access_iterator Iter>
constexpr
bool
operator<=(
    const basic_const_iterator<Iter>& _a,
    const basic_const_iterator<Iter>& _b
)
{
    return bool(_a.base() <= _b.base());
}

/**
 * @brief Compares a basic_const_iterator with another iterator with <=.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a.base() <= _b.
 */
template<random_access_iterator Iter,
         typename               Other>
    requires (    (!internal::is_basic_const<Other>::value)
               && totally_ordered_with<Iter, Other> )
constexpr
bool
operator<=(
    const basic_const_iterator<Iter>& _a,
    const Other&                      _b
)
{
    return bool(_a.base() <= _b);
}

/**
 * @brief Compares another iterator with a basic_const_iterator with <=.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a <= _b.base().
 */
template<random_access_iterator Iter,
         typename               Other>
    requires (    (!internal::is_basic_const<Other>::value)
               && totally_ordered_with<Iter, Other> )
constexpr
bool
operator<=(
    const Other&                      _a,
    const basic_const_iterator<Iter>& _b
)
{
    return bool(_a <= _b.base());
}

/**
 * @brief Compares the wrapped iterators of two basic_const_iterators with >=.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a.base() >= _b.base().
 */
template<random_access_iterator Iter>
constexpr
bool
operator>=(
    const basic_const_iterator<Iter>& _a,
    const basic_const_iterator<Iter>& _b
)
{
    return bool(_a.base() >= _b.base());
}

/**
 * @brief Compares a basic_const_iterator with another iterator with >=.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a.base() >= _b.
 */
template<random_access_iterator Iter,
         typename               Other>
    requires (    (!internal::is_basic_const<Other>::value)
               && totally_ordered_with<Iter, Other> )
constexpr
bool
operator>=(
    const basic_const_iterator<Iter>& _a,
    const Other&                      _b
)
{
    return bool(_a.base() >= _b);
}

/**
 * @brief Compares another iterator with a basic_const_iterator with >=.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a >= _b.base().
 */
template<random_access_iterator Iter,
         typename               Other>
    requires (    (!internal::is_basic_const<Other>::value)
               && totally_ordered_with<Iter, Other> )
constexpr
bool
operator>=(
    const Other&                      _a,
    const basic_const_iterator<Iter>& _b
)
{
    return bool(_a >= _b.base());
}

/**
 * @brief Orders the wrapped iterators of two basic_const_iterators by <=>.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a.base() <=> _b.base().
 */
template<random_access_iterator Iter>
    requires three_way_comparable<Iter>
constexpr
auto
operator<=>(
    const basic_const_iterator<Iter>& _a,
    const basic_const_iterator<Iter>& _b
)
{
    return (_a.base() <=> _b.base());
}

/**
 * @brief Orders a basic_const_iterator and another iterator by <=>.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a.base() <=> _b.
 */
template<random_access_iterator Iter,
         typename               Other>
    requires (    (!internal::is_basic_const<Other>::value)
               && totally_ordered_with<Iter, Other>
               && three_way_comparable_with<Iter, Other> )
constexpr
auto
operator<=>(
    const basic_const_iterator<Iter>& _a,
    const Other&                      _b
)
{
    return (_a.base() <=> _b);
}

#else

/**
 * @brief Compares a sentinel with a basic_const_iterator of its iterator.
 *
 * @param[in] _sent  the sentinel.
 * @param[in] _it    the iterator.
 * @return _it.base() == _sent.
 */
template<typename Iter,
         typename Sent>
RE_STD_CONSTEXPR
typename enable_if<
    conjunction<negation<internal::is_basic_const<Sent> >,
                internal::is_sentinel_for<Sent, Iter> >::value,
    bool>::type
operator==(
    const Sent&                       _sent,
    const basic_const_iterator<Iter>& _it
)
{
    return bool(_it.base() == _sent);
}

/**
 * @brief Compares two basic_const_iterators for inequality.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return !(_a == _b).
 */
template<typename IterA,
         typename IterB>
RE_STD_CONSTEXPR
typename enable_if<internal::is_sentinel_for<IterB, IterA>::value, bool>::type
operator!=(
    const basic_const_iterator<IterA>& _a,
    const basic_const_iterator<IterB>& _b
)
{
    return !(_a == _b);
}

/**
 * @brief Compares a basic_const_iterator with a sentinel for inequality.
 *
 * @param[in] _it    the iterator.
 * @param[in] _sent  the sentinel.
 * @return !(_it == _sent).
 */
template<typename Iter,
         typename Sent>
RE_STD_CONSTEXPR
typename enable_if<
    conjunction<negation<internal::is_basic_const<Sent> >,
                internal::is_sentinel_for<Sent, Iter> >::value,
    bool>::type
operator!=(
    const basic_const_iterator<Iter>& _it,
    const Sent&                       _sent
)
{
    return !(_it == _sent);
}

/**
 * @brief Compares a sentinel with a basic_const_iterator for inequality.
 *
 * @param[in] _sent  the sentinel.
 * @param[in] _it    the iterator.
 * @return !(_it == _sent).
 */
template<typename Iter,
         typename Sent>
RE_STD_CONSTEXPR
typename enable_if<
    conjunction<negation<internal::is_basic_const<Sent> >,
                internal::is_sentinel_for<Sent, Iter> >::value,
    bool>::type
operator!=(
    const Sent&                       _sent,
    const basic_const_iterator<Iter>& _it
)
{
    return !(_it == _sent);
}

/**
 * @brief Compares the wrapped iterators of two basic_const_iterators with <.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a.base() < _b.base().
 */
template<typename Iter>
RE_STD_CONSTEXPR
typename enable_if<internal::is_random_access_iterator<Iter>::value,
                   bool>::type
operator<(
    const basic_const_iterator<Iter>& _a,
    const basic_const_iterator<Iter>& _b
)
{
    return bool(_a.base() < _b.base());
}

/**
 * @brief Compares a basic_const_iterator with another iterator with <.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a.base() < _b.
 */
template<typename Iter,
         typename Other>
RE_STD_CONSTEXPR
typename enable_if<internal::is_ordered_with<Iter, Other>::value, bool>::type
operator<(
    const basic_const_iterator<Iter>& _a,
    const Other&                      _b
)
{
    return bool(_a.base() < _b);
}

/**
 * @brief Compares another iterator with a basic_const_iterator with <.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a < _b.base().
 */
template<typename Iter,
         typename Other>
RE_STD_CONSTEXPR
typename enable_if<internal::is_ordered_with<Iter, Other>::value, bool>::type
operator<(
    const Other&                      _a,
    const basic_const_iterator<Iter>& _b
)
{
    return bool(_a < _b.base());
}

/**
 * @brief Compares the wrapped iterators of two basic_const_iterators with >.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a.base() > _b.base().
 */
template<typename Iter>
RE_STD_CONSTEXPR
typename enable_if<internal::is_random_access_iterator<Iter>::value,
                   bool>::type
operator>(
    const basic_const_iterator<Iter>& _a,
    const basic_const_iterator<Iter>& _b
)
{
    return bool(_a.base() > _b.base());
}

/**
 * @brief Compares a basic_const_iterator with another iterator with >.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a.base() > _b.
 */
template<typename Iter,
         typename Other>
RE_STD_CONSTEXPR
typename enable_if<internal::is_ordered_with<Iter, Other>::value, bool>::type
operator>(
    const basic_const_iterator<Iter>& _a,
    const Other&                      _b
)
{
    return bool(_a.base() > _b);
}

/**
 * @brief Compares another iterator with a basic_const_iterator with >.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a > _b.base().
 */
template<typename Iter,
         typename Other>
RE_STD_CONSTEXPR
typename enable_if<internal::is_ordered_with<Iter, Other>::value, bool>::type
operator>(
    const Other&                      _a,
    const basic_const_iterator<Iter>& _b
)
{
    return bool(_a > _b.base());
}

/**
 * @brief Compares the wrapped iterators of two basic_const_iterators with <=.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a.base() <= _b.base().
 */
template<typename Iter>
RE_STD_CONSTEXPR
typename enable_if<internal::is_random_access_iterator<Iter>::value,
                   bool>::type
operator<=(
    const basic_const_iterator<Iter>& _a,
    const basic_const_iterator<Iter>& _b
)
{
    return bool(_a.base() <= _b.base());
}

/**
 * @brief Compares a basic_const_iterator with another iterator with <=.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a.base() <= _b.
 */
template<typename Iter,
         typename Other>
RE_STD_CONSTEXPR
typename enable_if<internal::is_ordered_with<Iter, Other>::value, bool>::type
operator<=(
    const basic_const_iterator<Iter>& _a,
    const Other&                      _b
)
{
    return bool(_a.base() <= _b);
}

/**
 * @brief Compares another iterator with a basic_const_iterator with <=.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a <= _b.base().
 */
template<typename Iter,
         typename Other>
RE_STD_CONSTEXPR
typename enable_if<internal::is_ordered_with<Iter, Other>::value, bool>::type
operator<=(
    const Other&                      _a,
    const basic_const_iterator<Iter>& _b
)
{
    return bool(_a <= _b.base());
}

/**
 * @brief Compares the wrapped iterators of two basic_const_iterators with >=.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a.base() >= _b.base().
 */
template<typename Iter>
RE_STD_CONSTEXPR
typename enable_if<internal::is_random_access_iterator<Iter>::value,
                   bool>::type
operator>=(
    const basic_const_iterator<Iter>& _a,
    const basic_const_iterator<Iter>& _b
)
{
    return bool(_a.base() >= _b.base());
}

/**
 * @brief Compares a basic_const_iterator with another iterator with >=.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a.base() >= _b.
 */
template<typename Iter,
         typename Other>
RE_STD_CONSTEXPR
typename enable_if<internal::is_ordered_with<Iter, Other>::value, bool>::type
operator>=(
    const basic_const_iterator<Iter>& _a,
    const Other&                      _b
)
{
    return bool(_a.base() >= _b);
}

/**
 * @brief Compares another iterator with a basic_const_iterator with >=.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a >= _b.base().
 */
template<typename Iter,
         typename Other>
RE_STD_CONSTEXPR
typename enable_if<internal::is_ordered_with<Iter, Other>::value, bool>::type
operator>=(
    const Other&                      _a,
    const basic_const_iterator<Iter>& _b
)
{
    return bool(_a >= _b.base());
}

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Returns the iterator _n ahead.
 *
 * @param[in] _it  the iterator.
 * @param[in] _n   the distance.
 * @return one that wraps _it.base() + _n.
 */
template<typename Iter>
RE_STD_CONSTEXPR
typename enable_if<internal::is_random_access_iterator<Iter>::value,
                   basic_const_iterator<Iter> >::type
operator+(
    const basic_const_iterator<Iter>& _it,
    iter_difference_t<Iter>           _n
)
{
    return basic_const_iterator<Iter>(_it.base() + _n);
}

/**
 * @brief Returns the iterator _n ahead of _it, the distance on the left.
 *
 * @param[in] _n   the distance.
 * @param[in] _it  the iterator.
 * @return _it + _n.
 */
template<typename Iter>
RE_STD_CONSTEXPR
typename enable_if<internal::is_random_access_iterator<Iter>::value,
                   basic_const_iterator<Iter> >::type
operator+(
    iter_difference_t<Iter>           _n,
    const basic_const_iterator<Iter>& _it
)
{
    return basic_const_iterator<Iter>(_it.base() + _n);
}

/**
 * @brief Returns the iterator _n back.
 *
 * @param[in] _it  the iterator.
 * @param[in] _n   the distance.
 * @return one that wraps _it.base() - _n.
 */
template<typename Iter>
RE_STD_CONSTEXPR
typename enable_if<internal::is_random_access_iterator<Iter>::value,
                   basic_const_iterator<Iter> >::type
operator-(
    const basic_const_iterator<Iter>& _it,
    iter_difference_t<Iter>           _n
)
{
    return basic_const_iterator<Iter>(_it.base() - _n);
}

/**
 * @brief Measures the distance between two basic_const_iterators.
 *
 * @param[in] _a  the left iterator.
 * @param[in] _b  the right iterator.
 * @return _a.base() - _b.base().
 */
template<typename IterA,
         typename IterB>
RE_STD_CONSTEXPR
typename enable_if<internal::is_sized_sentinel_for<IterB, IterA>::value,
                   iter_difference_t<IterA> >::type
operator-(
    const basic_const_iterator<IterA>& _a,
    const basic_const_iterator<IterB>& _b
)
{
    return _a.base() - _b.base();
}

/**
 * @brief Measures the distance from a sentinel to a basic_const_iterator.
 *
 * @param[in] _it    the iterator.
 * @param[in] _sent  the sentinel.
 * @return _it.base() - _sent.
 */
template<typename Iter,
         typename Sent>
RE_STD_CONSTEXPR
typename enable_if<
    conjunction<negation<internal::is_basic_const<Sent> >,
                internal::is_sized_sentinel_for<Sent, Iter> >::value,
    iter_difference_t<Iter> >::type
operator-(
    const basic_const_iterator<Iter>& _it,
    const Sent&                       _sent
)
{
    return _it.base() - _sent;
}

/**
 * @brief Measures the distance from a basic_const_iterator to a sentinel.
 *
 * @param[in] _sent  the sentinel.
 * @param[in] _it    the iterator.
 * @return _sent - _it.base().
 */
template<typename Iter,
         typename Sent>
RE_STD_CONSTEXPR
typename enable_if<
    conjunction<negation<internal::is_basic_const<Sent> >,
                internal::is_sized_sentinel_for<Sent, Iter> >::value,
    iter_difference_t<Iter> >::type
operator-(
    const Sent&                       _sent,
    const basic_const_iterator<Iter>& _it
)
{
    return _sent - _it.base();
}


//==============================================================================
// 4.  MAKING A CONSTANT FORM
//==============================================================================

/**
 * @brief Gives an iterator's constant form.
 *
 * @param[in] _it  the iterator.
 * @return a const_iterator<I>, made of _it.
 */
template<typename I>
RE_STD_CONSTEXPR
typename enable_if<internal::is_input_iterator<I>::value,
                   const_iterator<I> >::type
make_const_iterator(
    I _it
)
{
    return re_std::move(_it);
}

/**
 * @brief Gives a sentinel's constant form.
 *
 * @param[in] _sent  the sentinel.
 * @return a const_sentinel<S>, made of _sent.
 */
template<typename S>
RE_STD_CONSTEXPR
typename enable_if<internal::is_semiregular<S>::value,
                   const_sentinel<S> >::type
make_const_sentinel(
    S _sent
)
{
    return re_std::move(_sent);
}


//==============================================================================
// 5.  COMMON TYPE
//==============================================================================

namespace internal
{

    // const_common_type
    //   trait: the common type of a basic_const_iterator and something else:
    // none here.
    template<typename TypeA,
             typename TypeB,
             typename = void>
    struct const_common_type
    {};

    // const_common_type<TypeA, TypeB, enable_if<...>>
    //   trait: a basic_const_iterator of the common type of the iterators.
    template<typename TypeA,
             typename TypeB>
    struct const_common_type<
        TypeA,
        TypeB,
        typename enable_if<is_input_iterator<
            typename common_type<TypeA, TypeB>::type>::value>::type>
    {
        // type
        //   type: basic_const_iterator of their common type.
        typedef basic_const_iterator<
            typename common_type<TypeA, TypeB>::type> type;
    };

}  // internal

// common_type<basic_const_iterator<TypeA>, TypeB>
//   trait: that of the iterators, wrapped.
template<typename TypeA,
         typename TypeB>
struct common_type<basic_const_iterator<TypeA>, TypeB>
    : internal::const_common_type<TypeA, TypeB>
{};

// common_type<TypeB, basic_const_iterator<TypeA>>
//   trait: that of the iterators, wrapped.
template<typename TypeA,
         typename TypeB>
struct common_type<TypeB, basic_const_iterator<TypeA> >
    : internal::const_common_type<TypeA, TypeB>
{};

// common_type<basic_const_iterator<TypeA>, basic_const_iterator<TypeB>>
//   trait: that of the iterators, wrapped.
template<typename TypeA,
         typename TypeB>
struct common_type<basic_const_iterator<TypeA>, basic_const_iterator<TypeB> >
    : internal::const_common_type<TypeA, TypeB>
{};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_BASIC_CONST_ITERATOR_HPP
