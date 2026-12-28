/*******************************************************************************
* djinterp [re_std]                                            move_sentinel.hpp
*
* move_sentinel, the end of a sequence that is moved from:
*   A move_iterator beside a move_sentinel is what an iterator beside a sentinel
* is: it lets an algorithm move from a sequence whose end is no iterator.
*
*   std's is C++20's; this one is there from C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::move_sentinel, part of re_std's <iterator>;
* it needs C++11 or later.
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
* path:      /inc/re_std/cpp/iterator/move_sentinel.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_MOVE_SENTINEL_HPP
#define RE_STD_ITERATOR_MOVE_SENTINEL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../concepts/concept_traits.hpp"  // converts_to, takes_from
#include "../type_traits/type_traits.hpp"  // conjunction, enable_if, negation
#include "../utility/move.hpp"             // move
#include "./adaptor_members.hpp"           // RE_STD_INTERNAL_COMPARISON
#include "./iter_difference_t.hpp"         // iter_difference_t
#include "./iterator_checks.hpp"           // is_sized_sentinel_for
#include "./move_iterator.hpp"             // move_iterator


namespace re_std
{

// move_sentinel
//   class: wraps a sentinel, for move_iterators.
template<typename Sent>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires semiregular<Sent>
#endif
class move_sentinel
{
public:
    /**
     * @brief Wraps a value-initialized sentinel.
     */
    RE_STD_CONSTEXPR
    move_sentinel()
        : m_last()
    {}

    /**
     * @brief Wraps _last.
     *
     * @param[in] _last  the sentinel.
     */
    RE_STD_CONSTEXPR explicit
    move_sentinel(
        Sent _last
    )
        : m_last(re_std::move(_last))
    {}

    /**
     * @brief Converts the wrapper of a convertible sentinel.
     *
     * @param[in] _other  that wrapper.
     */
    template<typename Other,
             typename = typename enable_if<
                 conjunction<negation<is_same<Other, Sent> >,
                             internal::converts_to<const Other&,
                                                   Sent> >::value>::type>
    RE_STD_CONSTEXPR
    move_sentinel(
        const move_sentinel<Other>& _other
    )
        : m_last(_other.base())
    {}

    /**
     * @brief Assigns from the wrapper of a sentinel that can be assigned.
     *
     * @param[in] _other  that wrapper.
     * @return *this.
     */
    template<typename Other,
             typename = typename enable_if<
                 conjunction<negation<is_same<Other, Sent> >,
                             internal::takes_from<Sent&,
                                                  const Other&> >::value>::type>
    RE_STD_CONSTEXPR_CPP14
    move_sentinel& operator=(
        const move_sentinel<Other>& _other
    )
    {
        m_last = _other.base();

        return *this;
    }

    /**
     * @brief Returns the wrapped sentinel.
     *
     * @return a copy of it.
     */
    RE_STD_CONSTEXPR
    Sent base() const
    {
        return m_last;
    }

private:
    Sent m_last;
};

/**
 * @brief Tells whether a move_iterator has got to the end.
 *
 * @param[in] _it    the iterator.
 * @param[in] _sent  the end.
 * @return _it.base() == _sent.base().
 */
template<typename Iter,
         typename Sent>
RE_STD_CONSTEXPR
RE_STD_INTERNAL_COMPARISON(Iter, ==, Sent)
operator==(
    const move_iterator<Iter>& _it,
    const move_sentinel<Sent>& _sent
)
{
    return _it.base() == _sent.base();
}

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Tells whether a move_iterator has got to the end, which stands on the
 *        left.
 *
 * @param[in] _sent  the end.
 * @param[in] _it    the iterator.
 * @return _it == _sent.
 */
template<typename Iter,
         typename Sent>
RE_STD_CONSTEXPR
RE_STD_INTERNAL_COMPARISON(Iter, ==, Sent)
operator==(
    const move_sentinel<Sent>& _sent,
    const move_iterator<Iter>& _it
)
{
    return (_it == _sent);
}

/**
 * @brief Tells whether a move_iterator has not yet got to the end.
 *
 * @param[in] _it    the iterator.
 * @param[in] _sent  the end.
 * @return !(_it == _sent).
 */
template<typename Iter,
         typename Sent>
RE_STD_CONSTEXPR
RE_STD_INTERNAL_COMPARISON(Iter, ==, Sent)
operator!=(
    const move_iterator<Iter>& _it,
    const move_sentinel<Sent>& _sent
)
{
    return !(_it == _sent);
}

/**
 * @brief Tells whether a move_iterator has not yet got to the end, which stands
 *        on the left.
 *
 * @param[in] _sent  the end.
 * @param[in] _it    the iterator.
 * @return !(_it == _sent).
 */
template<typename Iter,
         typename Sent>
RE_STD_CONSTEXPR
RE_STD_INTERNAL_COMPARISON(Iter, ==, Sent)
operator!=(
    const move_sentinel<Sent>& _sent,
    const move_iterator<Iter>& _it
)
{
    return !(_it == _sent);
}

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Measures how far it is from a move_iterator to the end.
 *
 * @param[in] _sent  the end.
 * @param[in] _it    the iterator.
 * @return _sent.base() - _it.base().
 */
template<typename Sent,
         typename Iter>
RE_STD_CONSTEXPR
typename enable_if<internal::is_sized_sentinel_for<Sent, Iter>::value,
                   iter_difference_t<Iter> >::type
operator-(
    const move_sentinel<Sent>& _sent,
    const move_iterator<Iter>& _it
)
{
    return _sent.base() - _it.base();
}

/**
 * @brief Measures how far it is from the end back to a move_iterator.
 *
 * @param[in] _it    the iterator.
 * @param[in] _sent  the end.
 * @return _it.base() - _sent.base().
 */
template<typename Iter,
         typename Sent>
RE_STD_CONSTEXPR
typename enable_if<internal::is_sized_sentinel_for<Sent, Iter>::value,
                   iter_difference_t<Iter> >::type
operator-(
    const move_iterator<Iter>& _it,
    const move_sentinel<Sent>& _sent
)
{
    return _it.base() - _sent.base();
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_ITERATOR_MOVE_SENTINEL_HPP
