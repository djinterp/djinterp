/*******************************************************************************
* djinterp [re_std]                                                 subrange.hpp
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
*   Include this header for re_std::subrange, re_std::advance, re_std::next and
* re_std::prev, part of re_std's <ranges>; it needs C++11 or later.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no RE_STD_CFG_ knob changes it; the language level config.hpp finds
* chooses what it declares.
*
*
* path:      /inc/re_std/cpp/ranges/subrange.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.11
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SUBRANGE (primary template)
    ---------------------------
2.  SUBRANGE (sized specialisation)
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
// 1.  SUBRANGE (primary template)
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
    // size type derived from iterator_traits. Used only when sized.
    typedef typename iterator_traits<Iter>::difference_type difference_type;

public:
    // iterator
    //   alias: re-export of the iterator template parameter.
    typedef Iter   iterator;

    // sentinel
    //   alias: re-export of the sentinel template parameter.
    typedef Sent   sentinel;

    // default ctor
    //   function: value-initialised iterator and sentinel.
    RE_STD_CONSTEXPR
    subrange()
        : m_begin(),
          m_end()
    {}

    // value ctor (iter, sent)
    //   function: pair-of-endpoints construction. The kind is
    // unsized here — clients constructing a sized subrange via the
    // primary template must use the (iter, sent, size) overload.
    RE_STD_CONSTEXPR
    subrange(
        Iter _b,
        Sent _e
    )
        : m_begin(static_cast<Iter&&>(_b)),
          m_end(static_cast<Sent&&>(_e))
    {}

    // value ctor (iter, sent, size)
    //   function: sized-form construction. The size argument is
    // accepted on the primary template for API uniformity but is
    // not cached here; lookups go through end - begin. Overrides
    // are provided in the sized specialisation below.
    RE_STD_CONSTEXPR
    subrange(
        Iter                _b,
        Sent                _e,
        difference_type      // _n  - intentionally unnamed, unused
    )
        : m_begin(static_cast<Iter&&>(_b)),
          m_end(static_cast<Sent&&>(_e))
    {}

    // begin
    //   function: returns the start iterator.
    RE_STD_CONSTEXPR Iter
    begin() const
    {
        return m_begin;
    }

    // end
    //   function: returns the sentinel.
    RE_STD_CONSTEXPR Sent
    end() const
    {
        return m_end;
    }

    // empty
    //   function: shadows view_interface::empty for the common
    // iter == sent case. (view_interface's version still works.)
    RE_STD_CONSTEXPR bool
    empty() const
    {
        return (m_begin == m_end);
    }

    // size (sized-only, via lazy SFINAE on sentinel - iterator)
    //   function: end() - begin(). Instantiates only when the
    // expression is well-formed. The signature uses a deduced
    // trailing return type so SFINAE applies on instantiation.
    RE_STD_CONSTEXPR
    auto
    size() const
        -> decltype(re_std::declval<Sent const&>() -
                    re_std::declval<Iter const&>())
    {
        return (m_end - m_begin);
    }

    // advance
    //   function: advances begin() by _n positions. Returns
    // a reference to *this for chaining.
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    subrange&
    advance(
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
        for (; _n < 0; ++_n)
        {
            --m_begin;
        }

        return *this;
    }

    // next
    //   function: returns a copy of *this with begin() advanced by
    // _n positions.
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    subrange
    next(
        difference_type _n = 1
    ) const
    {
        subrange result(*this);
        result.advance(_n);
        return result;
    }

    // prev
    //   function: returns a copy of *this with begin() retreated by
    // _n positions.
    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    subrange
    prev(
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
// 2.  SUBRANGE (sized specialisation)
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
    typedef typename iterator_traits<Iter>::difference_type difference_type;

public:
    typedef Iter   iterator;
    typedef Sent   sentinel;

    // default ctor
    RE_STD_CONSTEXPR
    subrange()
        : m_begin(),
          m_end(),
          m_size(0)
    {}

    // value ctor (iter, sent, size)
    //   function: required form for the sized specialisation —
    // size must be supplied because we cannot compute it
    // automatically on a non-sized-sentinel pair.
    RE_STD_CONSTEXPR
    subrange(
        Iter           _b,
        Sent           _e,
        difference_type _n
    )
        : m_begin(static_cast<Iter&&>(_b)),
          m_end(static_cast<Sent&&>(_e)),
          m_size(_n)
    {}

    // value ctor (iter, sent) - sized-sentinel path
    //   function: kept for source compatibility with the unsized
    // primary; the size is computed once via sentinel arithmetic
    // and cached. Instantiates only when Sent - Iter is
    // well-formed.
    RE_STD_CONSTEXPR
    subrange(
        Iter _b,
        Sent _e
    )
        : m_begin(static_cast<Iter&&>(_b)),
          m_end(static_cast<Sent&&>(_e)),
          m_size(_e - _b)
    {}

    RE_STD_CONSTEXPR Iter
    begin() const
    {
        return m_begin;
    }

    RE_STD_CONSTEXPR Sent
    end() const
    {
        return m_end;
    }

    RE_STD_CONSTEXPR bool
    empty() const
    {
        return (m_size == 0);
    }

    // size (cached)
    //   function: returns the cached size. O(1) regardless of
    // iterator category.
    RE_STD_CONSTEXPR difference_type
    size() const
    {
        return m_size;
    }

    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    subrange&
    advance(
        difference_type _n
    )
    {
        for (; _n > 0 && m_size > 0; --_n, --m_size)
        {
            ++m_begin;
        }
        for (; _n < 0; ++_n, ++m_size)
        {
            --m_begin;
        }

        return *this;
    }

    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    subrange
    next(
        difference_type _n = 1
    ) const
    {
        subrange result(*this);
        result.advance(_n);
        return result;
    }

    RE_STD_CONSTEXPR_CPP14 RE_STD_INLINE
    subrange
    prev(
        difference_type _n = 1
    ) const
    {
        subrange result(*this);
        result.advance(-_n);
        return result;
    }

private:
    Iter           m_begin;
    Sent           m_end;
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
