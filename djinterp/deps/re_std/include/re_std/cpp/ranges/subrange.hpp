/*******************************************************************************
* re_std [ranges]                                                   subrange.hpp
*
* subrange class template header:
*   Provides the C++20 iterator/sentinel pair view. subrange<I, S, K>
* models a contiguous slice of a larger range without owning the
* underlying storage. Selecting K = subrange_kind::sized adds a
* cached size field; K = subrange_kind::unsized omits it (saves a
* word when the size can always be computed by sentinel arithmetic).
*
*   PORTABILITY:
*   - Requires alias templates, decltype, rvalue refs, default
*     template arguments on functions. Available C++11+ only.
*   - Concepts (range, sized_sentinel_for, etc.) are emulated via
*     SFINAE where present in the C++20 contract — many spots in the
*     standard's contract are just left to lazy template instantiation
*     here, exactly as with view_interface.
*   - Specialises enable_borrowed_range<subrange<...>> to true,
*     mirroring the std::ranges::enable_borrowed_range opt-in for
*     std::ranges::subrange.
*
* HOW TO USE
* ----------
*   Include this header for re_std::subrange, part of re_std's <ranges>; it
* needs C++11 or later.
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
* path:      /include/re_std/cpp/ranges/subrange.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SUBRANGE (PRIMARY TEMPLATE)
    ---------------------------
2.  SUBRANGE (SIZED SPECIALISATION)
    -------------------------------
3.  BORROWED_RANGE OPT-IN
    ---------------------
*/

#ifndef RE_STD_RANGES_SUBRANGE_HPP
#define RE_STD_RANGES_SUBRANGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "../utility/declval.hpp"           // declval
#include "./subrange_kind.hpp"              // subrange_kind
#include "./view_interface.hpp"             // view_interface
#include "./enable_borrowed_range.hpp"      // enable_borrowed_range


namespace re_std
{


//==============================================================================
// 1.  SUBRANGE (PRIMARY TEMPLATE)
//==============================================================================

// subrange
//   class: iterator/sentinel pair. CRTP-derives from view_interface
// to inherit empty / front / back / operator[] / operator bool /
// data. size() is provided here only when Kind is sized OR when
// the sentinel supports operator- with the iterator.
template<typename Iter,
         typename Sent = Iter,
         subrange_kind Kind = subrange_kind::unsized>
class subrange
    : public view_interface<subrange<Iter, Sent, Kind> >
{
private:
    // difference_type
    //   type: the iterator's difference type, from iterator_traits; the sized
    // subrange keeps its size in it.
    typedef typename iterator_traits<Iter>::difference_type difference_type;

public:
    // iterator
    //   alias: re-export of the iterator template parameter.
    typedef Iter iterator;

    // sentinel
    //   alias: re-export of the sentinel template parameter.
    typedef Sent sentinel;

    /**
     * @brief Constructs a subrange of a value-initialized iterator and
     *        sentinel.
     */
    RE_STD_CONSTEXPR
    subrange()
        : m_begin(),
          m_end()
    {}

    /**
     * @brief Constructs the subrange from _b to _e.
     *
     * @note The primary template is unsized; a sized subrange takes its size
     *       through the three-argument form.
     *
     * @param[in] _b  the first position.
     * @param[in] _e  the sentinel that ends it.
     */
    RE_STD_CONSTEXPR
    subrange(
        Iter _b,
        Sent _e
    )
        : m_begin(static_cast<Iter&&>(_b)),
          m_end(static_cast<Sent&&>(_e))
    {}

    /**
     * @brief Constructs the subrange from _b to _e, accepting a size it does
     *        not keep.
     *
     * @note The size is taken for a uniform interface; the primary template
     *       computes size() as end minus begin, and the sized specialization
     *       keeps it.
     *
     * @param[in] _b  the first position.
     * @param[in] _e  the sentinel that ends it.
     */
    RE_STD_CONSTEXPR
    subrange(
        Iter _b,
        Sent _e,
        difference_type
    )
        : m_begin(static_cast<Iter&&>(_b)),
          m_end(static_cast<Sent&&>(_e))
    {}

    /**
     * @brief Returns the first position.
     *
     * @return a copy of the iterator.
     */
    RE_STD_CONSTEXPR
    Iter begin() const
    {
        return m_begin;
    }

    /**
     * @brief Returns the sentinel.
     *
     * @return a copy of the sentinel.
     */
    RE_STD_CONSTEXPR
    Sent end() const
    {
        return m_end;
    }

    /**
     * @brief Tests whether the iterator equals the sentinel. Hides
     *        view_interface's empty(), which would give the same answer.
     *
     * @return true when the subrange has no elements.
     */
    RE_STD_CONSTEXPR
    bool empty() const
    {
        return (m_begin == m_end);
    }

    /**
     * @brief Returns the sentinel minus the iterator.
     *
     * @note A template, so that it is checked only when called: it exists where
     *       that subtraction does.
     *
     * @return the element count.
     */
    template<typename Last = Sent,
             typename First = Iter>
    RE_STD_CONSTEXPR
    auto size() const
        -> decltype(re_std::declval<Last const&>() -
                    re_std::declval<First const&>())
    {
        return (m_end - m_begin);
    }

    /**
     * @brief Moves the first position forward by _n, or back where _n is
     *        negative.
     *
     * @param[in] _n  the number of positions to move.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    subrange& advance(
        difference_type _n
    )
    {
        // for input/forward iterators advance() in <iterator> handles
        // positive n; for bidirectional/random it handles negative as
        // well. The cost is iterator_category-dependent.
        for (; _n > 0; --_n)
        {
            ++m_begin;
        }
        // a negative count moves back
        for (; _n < 0; ++_n)
        {
            --m_begin;
        }

        return *this;
    }

    /**
     * @brief Returns a copy of the subrange with its first position _n further
     *        on.
     *
     * @param[in] _n  the number of positions to move.
     * @return the moved copy.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    subrange next(
        difference_type _n = 1
    ) const
    {
        subrange result(*this);
        result.advance(_n);

        return result;
    }

    /**
     * @brief Returns a copy of the subrange with its first position _n further
     *        back.
     *
     * @param[in] _n  the number of positions to move back.
     * @return the moved copy.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    subrange prev(
        difference_type _n = 1
    ) const
    {
        subrange result(*this);
        result.advance(-_n);

        return result;
    }

private:
    Iter m_begin;
    Sent m_end;
};


//==============================================================================
// 2.  SUBRANGE (SIZED SPECIALISATION)
//==============================================================================

// subrange<Iter, Sent, sized>
//   class: stores an explicit cached size alongside the
// iterator/sentinel pair. Used when the underlying sentinel is not
// sized_sentinel_for the iterator (so end - begin is not O(1)) but
// the size is known up front.
template<typename Iter,
         typename Sent>
class subrange<Iter, Sent, subrange_kind::sized>
    : public view_interface<subrange<Iter, Sent, subrange_kind::sized> >
{
private:
    // difference_type
    //   type: the iterator's difference type, from iterator_traits; the sized
    // subrange keeps its size in it.
    typedef typename iterator_traits<Iter>::difference_type difference_type;

public:
    // iterator
    //   type: the iterator type, Iter.
    typedef Iter iterator;

    // sentinel
    //   type: the sentinel type, Sent.
    typedef Sent sentinel;

    /**
     * @brief Constructs a sized subrange of a value-initialized iterator and
     *        sentinel, of size 0.
     */
    RE_STD_CONSTEXPR
    subrange()
        : m_begin(),
          m_end(),
          m_size(0)
    {}

    /**
     * @brief Constructs the sized subrange from _b to _e, of _n elements.
     *
     * @note The size must be given: the sentinel cannot be subtracted from the
     *       iterator to find it.
     *
     * @param[in] _b  the first position.
     * @param[in] _e  the sentinel that ends it.
     * @param[in] _n  the number of elements from _b to _e.
     */
    RE_STD_CONSTEXPR
    subrange(
        Iter            _b,
        Sent            _e,
        difference_type _n
    )
        : m_begin(static_cast<Iter&&>(_b)),
          m_end(static_cast<Sent&&>(_e)),
          m_size(_n)
    {}

    /**
     * @brief Constructs the sized subrange from _b to _e, finding the size as
     *        _e minus _b, once.
     *
     * @note Kept so that code written for the unsized form compiles; it exists
     *       only where that subtraction does.
     *
     * @param[in] _b  the first position.
     * @param[in] _e  the sentinel that ends it.
     */
    RE_STD_CONSTEXPR
    subrange(
        Iter _b,
        Sent _e
    )
        : m_begin(static_cast<Iter&&>(_b)),
          m_end(static_cast<Sent&&>(_e)),
          m_size(_e - _b)
    {}

    /**
     * @brief Returns the first position.
     *
     * @return a copy of the iterator.
     */
    RE_STD_CONSTEXPR
    Iter begin() const
    {
        return m_begin;
    }

    /**
     * @brief Returns the sentinel.
     *
     * @return a copy of the sentinel.
     */
    RE_STD_CONSTEXPR
    Sent end() const
    {
        return m_end;
    }

    /**
     * @brief Tests whether the kept size is 0.
     *
     * @return true when the subrange has no elements.
     */
    RE_STD_CONSTEXPR
    bool empty() const
    {
        return (m_size == 0);
    }

    /**
     * @brief Returns the kept size, in constant time whatever the iterator.
     *
     * @return the element count.
     */
    RE_STD_CONSTEXPR
    difference_type size() const
    {
        return m_size;
    }

    /**
     * @brief Moves the first position forward by _n, no further than the end,
     *        or back where _n is negative; the kept size follows.
     *
     * @param[in] _n  the number of positions to move.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    subrange& advance(
        difference_type _n
    )
    {
        // forward, no further than the end
        for (;
             ( (_n > 0) &&
               (m_size > 0) );
             --_n, --m_size)
        {
            ++m_begin;
        }
        // a negative count moves back, the size growing
        for (; _n < 0; ++_n, ++m_size)
        {
            --m_begin;
        }

        return *this;
    }

    /**
     * @brief Returns a copy of the subrange with its first position _n further
     *        on.
     *
     * @param[in] _n  the number of positions to move.
     * @return the moved copy.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    subrange next(
        difference_type _n = 1
    ) const
    {
        subrange result(*this);
        result.advance(_n);

        return result;
    }

    /**
     * @brief Returns a copy of the subrange with its first position _n further
     *        back.
     *
     * @param[in] _n  the number of positions to move back.
     * @return the moved copy.
     */
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    subrange prev(
        difference_type _n = 1
    ) const
    {
        subrange result(*this);
        result.advance(-_n);

        return result;
    }

private:
    Iter            m_begin;
    Sent            m_end;
    difference_type m_size;
};


//==============================================================================
// 3.  BORROWED_RANGE OPT-IN
//==============================================================================

// enable_borrowed_range<subrange<I, S, K>>
//   trait: subrange is a borrowed_range — its iterators remain
// valid after the subrange itself is destroyed because the subrange
// does not own the underlying storage.
template<typename Iter,
         typename Sent,
         subrange_kind Kind>
struct enable_borrowed_range<subrange<Iter, Sent, Kind> >
    : true_type
{};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_SUBRANGE_HPP
