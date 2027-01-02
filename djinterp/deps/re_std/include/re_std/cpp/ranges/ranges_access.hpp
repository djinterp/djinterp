/*******************************************************************************
* re_std [ranges]                                              ranges_access.hpp
*
* ranges access CPO header:
*   Provides the C++20 ranges::begin / end / cbegin / cend / rbegin /
* rend / crbegin / crend / size / ssize / empty / data / cdata
* customisation point objects (niebloids). All 13 live in the
* nested namespace re_std::ranges:: to avoid colliding with the
* existing flat-namespace re_std::begin et al. ordinary-template
* overloads shipped in <iterator>.
*
*   FILE ORGANISATION:
*   This is a single-file batch for all 13 CPOs — a deliberate
* deviation from re_std's usual one-file-per-symbol convention. The
* CPOs share design heavily (priority-based dispatch with poison-
* pill ADL discovery) and the cross-references between them (cbegin
* uses begin; ssize uses size; empty uses size and begin/end; data
* uses begin) would otherwise force ~13 small files to all
* #include one another.
*
*   DISPATCH PATTERN (per CPO):
*   Each ranges:: CPO is a function-object whose operator() routes
* through a chain of priority-tagged impl overloads:
*   priority<3>  — array specialisation (when applicable)
*   priority<2>  — member function call (r.begin() / r.size() / ...)
*   priority<1>  — ADL-found free function (begin(r) / size(r) / ...)
*   priority<0>  — computed fallback (e.g. ranges::size from end - begin)
*
*   The dispatcher namespace declares a deleted poison-pill version
* of the looked-up name (e.g. void begin() = delete;) so that the
* unqualified call inside priority<1> uses ADL augmentation rather
* than recursing into the CPO itself.
*
*   PORTABILITY:
*   - C++11+; uses trailing-return-types throughout.
*   - C++17+ uses inline-constexpr CPO instances; C++11/14 use
*     static-constexpr instances (the same pattern as iter_move).
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::begin, re_std::ranges::end,
* re_std::ranges::size, re_std::ranges::ssize, re_std::ranges::empty,
* re_std::ranges::data, re_std::ranges::cbegin, re_std::ranges::cend,
* re_std::ranges::rbegin, re_std::ranges::rend, re_std::ranges::crbegin,
* re_std::ranges::crend and re_std::ranges::cdata, part of re_std's <ranges>; it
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
* path:      /include/re_std/cpp/ranges/ranges_access.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PRIORITY HIERARCHY (SHARED)
    ---------------------------
2.  RANGES::BEGIN
    -------------
3.  RANGES::END
    -----------
4.  RANGES::SIZE
    ------------
5.  RANGES::SSIZE (SIGNED SIZE)
    ---------------------------
6.  RANGES::EMPTY
    -------------
7.  RANGES::DATA
    ------------
8.  RANGES::CBEGIN  /  RANGES::CEND
    -------------------------------
9.  RANGES::RBEGIN  /  RANGES::REND
    -------------------------------
10.  RANGES::CRBEGIN  /  RANGES::CREND  /  RANGES::CDATA
     ---------------------------------------------------
*/

#ifndef RE_STD_RANGES_ACCESS_HPP
#define RE_STD_RANGES_ACCESS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t, std::ptrdiff_t

#include "../type_traits/type_traits.hpp"        // make_signed, decay,
                                                 // enable_if, is_same
#include "../iterator/iterator_traits.hpp"       // iterator_traits
#include "../iterator/reverse_iterator.hpp"      // reverse_iterator, operator
#include "../iterator/basic_const_iterator.hpp"  // basic_const_iterator


namespace re_std
{
namespace ranges
{


//==============================================================================
// 1.  PRIORITY HIERARCHY (SHARED)
//==============================================================================

namespace internal
{

    // priority<N>
    //   struct: an overload rank: priority<N> converts to every lower one, so
    // the overload taking the highest rank wins.
    template<int N>
    struct priority : priority<N - 1>
    {};

    // priority<0>
    //   struct: the lowest rank, which every priority<N> converts to.
    template<>
    struct priority<0>
    {};
}


//==============================================================================
// 2.  RANGES::BEGIN
//==============================================================================

namespace begin_fn
{
    // a poison pill: the unqualified begin(_r) call below finds a begin
    // by argument-dependent lookup only, never the ranges::begin object
    // in the namespace around this one
    void begin() = delete;

    /**
     * @brief Gives an array's first element's address. The overload taken
     *        first.
     *
     * @param[in] _arr  the array.
     * @return the array itself, decayed to a pointer.
     */
    template<typename T,
             std::size_t N>
    RE_STD_CONSTEXPR_INLINE
    T*
    impl(
        T (&_arr)[N],
        internal::priority<3>
    ) RE_STD_NOEXCEPT
    {
        return _arr + 0;
    }

    /**
     * @brief Gives the range's own begin(). Taken where the range has one and
     *        is not an array.
     *
     * @param[in] _r  the range.
     * @return _r.begin().
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    auto
    impl(
        R&& _r,
        internal::priority<2>
    ) -> decltype(static_cast<R&&>(_r).begin())
    {
        return static_cast<R&&>(_r).begin();
    }

    /**
     * @brief Gives the begin() argument-dependent lookup finds for the range.
     *        Taken last.
     *
     * @param[in] _r  the range.
     * @return begin(_r).
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    auto
    impl(
        R&& _r,
        internal::priority<1>
    ) -> decltype(begin(static_cast<R&&>(_r)))
    {
        return begin(static_cast<R&&>(_r));
    }

    // fn
    //   struct: the function object behind ranges::begin.
    struct fn
    {
        /**
         * @brief Returns the range's begin, as ranges::begin does: the first of
         *        the overloads below that applies.
         *
         * @param[in] _r  the range.
         * @return its begin iterator.
         */
        template<typename R>
        RE_STD_CONSTEXPR_INLINE
        auto operator()(
            R&& _r
        ) const -> decltype(impl(static_cast<R&&>(_r), internal::priority<3>()))
        {
            return impl(static_cast<R&&>(_r),
                        internal::priority<3>());
        }
    };
}

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
inline RE_STD_CONSTEXPR begin_fn::fn begin = begin_fn::fn();
#else
static RE_STD_CONSTEXPR begin_fn::fn begin = begin_fn::fn();
#endif


//==============================================================================
// 3.  RANGES::END
//==============================================================================

namespace end_fn
{
    // the poison pill, as in begin_fn
    void end() = delete;

    /**
     * @brief Gives the address one past an array's last element. The overload
     *        taken first.
     *
     * @param[in] _arr  the array.
     * @return the array plus its bound.
     */
    template<typename T,
             std::size_t N>
    RE_STD_CONSTEXPR_INLINE
    T*
    impl(
        T (&_arr)[N],
        internal::priority<3>
    ) RE_STD_NOEXCEPT
    {
        return _arr + N;
    }

    /**
     * @brief Gives the range's own end(). Taken where the range has one and is
     *        not an array.
     *
     * @param[in] _r  the range.
     * @return _r.end().
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    auto
    impl(
        R&& _r,
        internal::priority<2>
    ) -> decltype(static_cast<R&&>(_r).end())
    {
        return static_cast<R&&>(_r).end();
    }

    /**
     * @brief Gives the end() argument-dependent lookup finds for the range.
     *        Taken last.
     *
     * @param[in] _r  the range.
     * @return end(_r).
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    auto
    impl(
        R&& _r,
        internal::priority<1>
    ) -> decltype(end(static_cast<R&&>(_r)))
    {
        return end(static_cast<R&&>(_r));
    }

    // fn
    //   struct: the function object behind ranges::end.
    struct fn
    {
        /**
         * @brief Returns the range's end, as ranges::end does: the first of the
         *        overloads below that applies.
         *
         * @param[in] _r  the range.
         * @return its end, an iterator or a sentinel.
         */
        template<typename R>
        RE_STD_CONSTEXPR_INLINE
        auto operator()(
            R&& _r
        ) const -> decltype(impl(static_cast<R&&>(_r), internal::priority<3>()))
        {
            return impl(static_cast<R&&>(_r),
                        internal::priority<3>());
        }
    };
}

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
inline RE_STD_CONSTEXPR end_fn::fn end = end_fn::fn();
#else
static RE_STD_CONSTEXPR end_fn::fn end = end_fn::fn();
#endif


//==============================================================================
// 4.  RANGES::SIZE
//==============================================================================

namespace size_fn
{
    // the poison pill, as in begin_fn
    void size() = delete;

    /**
     * @brief Gives an array's bound. The overload taken first.
     *
     * @return N.
     */
    template<typename T,
             std::size_t N>
    RE_STD_CONSTEXPR_INLINE
    std::size_t
    impl(
        T (&)[N],
        internal::priority<3>
    ) RE_STD_NOEXCEPT
    {
        return N;
    }

    /**
     * @brief Gives the range's own size(). Taken where the range has one and is
     *        not an array.
     *
     * @param[in] _r  the range.
     * @return _r.size().
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    auto
    impl(
        R&& _r,
        internal::priority<2>
    ) -> decltype(static_cast<R&&>(_r).size())
    {
        return static_cast<R&&>(_r).size();
    }

    /**
     * @brief Gives the size() argument-dependent lookup finds for the range.
     *
     * @param[in] _r  the range.
     * @return size(_r).
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    auto
    impl(
        R&& _r,
        internal::priority<1>
    ) -> decltype(size(static_cast<R&&>(_r)))
    {
        return size(static_cast<R&&>(_r));
    }

    /**
     * @brief Gives the range's end minus its begin, where they can be
     *        subtracted. Taken last.
     *
     * @param[in] _r  the range.
     * @return the element count.
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    auto
    impl(
        R&& _r,
        internal::priority<0>
    ) -> decltype(ranges::end(_r) - ranges::begin(_r))
    {
        return ranges::end(_r) - ranges::begin(_r);
    }

    // fn
    //   struct: the function object behind ranges::size.
    struct fn
    {
        /**
         * @brief Returns the range's size, as ranges::size does: the first of
         *        the overloads below that applies.
         *
         * @param[in] _r  the range.
         * @return its element count, unsigned as the overload gives it.
         */
        template<typename R>
        RE_STD_CONSTEXPR_INLINE
        auto operator()(
            R&& _r
        ) const -> decltype(impl(static_cast<R&&>(_r), internal::priority<3>()))
        {
            return impl(static_cast<R&&>(_r),
                        internal::priority<3>());
        }
    };
}

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
inline RE_STD_CONSTEXPR size_fn::fn size = size_fn::fn();
#else
static RE_STD_CONSTEXPR size_fn::fn size = size_fn::fn();
#endif


//==============================================================================
// 5.  RANGES::SSIZE (SIGNED SIZE)
//==============================================================================

namespace ssize_fn
{
    // fn
    //   struct: the function object behind ranges::ssize.
    struct fn
    {
        /**
         * @brief Returns the range's size as a signed number, as ranges::ssize
         *        does.
         *
         * @param[in] _r  the range.
         * @return ranges::size(_r), converted to its signed type.
         */
        template<typename R>
        RE_STD_CONSTEXPR_INLINE
        auto operator()(
            R&& _r
        ) const
            -> typename make_signed<
                   typename decay<decltype(ranges::size(_r))>::type
               >::type
        {
            typedef typename make_signed<
                typename decay<decltype(ranges::size(_r))>::type
            >::type signed_size_t;

            return static_cast<signed_size_t>(ranges::size(_r));
        }
    };
}

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
inline RE_STD_CONSTEXPR ssize_fn::fn ssize = ssize_fn::fn();
#else
static RE_STD_CONSTEXPR ssize_fn::fn ssize = ssize_fn::fn();
#endif


//==============================================================================
// 6.  RANGES::EMPTY
//==============================================================================

namespace empty_fn
{
    /**
     * @brief Gives the range's own empty(), as a bool. The overload taken
     *        first.
     *
     * @param[in] _r  the range.
     * @return _r.empty().
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    auto
    impl(
        R&& _r,
        internal::priority<3>
    ) -> decltype(static_cast<bool>(static_cast<R&&>(_r).empty()))
    {
        return static_cast<bool>(static_cast<R&&>(_r).empty());
    }

    /**
     * @brief Tests whether ranges::size of the range is 0, where it has a size.
     *
     * @param[in] _r  the range.
     * @return true when the size is 0.
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    auto
    impl(
        R&& _r,
        internal::priority<2>
    ) -> decltype(ranges::size(_r) == 0)
    {
        return ranges::size(_r) == 0;
    }

    /**
     * @brief Tests whether the range's begin equals its end. Taken last.
     *
     * @param[in] _r  the range.
     * @return true when they are equal.
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    auto
    impl(
        R&& _r,
        internal::priority<1>
    ) -> decltype(static_cast<bool>(ranges::begin(_r) == ranges::end(_r)))
    {
        return static_cast<bool>(ranges::begin(_r) == ranges::end(_r));
    }

    // fn
    //   struct: the function object behind ranges::empty.
    struct fn
    {
        /**
         * @brief Returns whether the range is empty, as ranges::empty does: the
         *        first of the overloads below that applies.
         *
         * @param[in] _r  the range.
         * @return true when it has no elements.
         */
        template<typename R>
        RE_STD_CONSTEXPR_INLINE
        auto operator()(
            R&& _r
        ) const -> decltype(impl(static_cast<R&&>(_r), internal::priority<3>()))
        {
            return impl(static_cast<R&&>(_r),
                        internal::priority<3>());
        }
    };
}

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
inline RE_STD_CONSTEXPR empty_fn::fn empty = empty_fn::fn();
#else
static RE_STD_CONSTEXPR empty_fn::fn empty = empty_fn::fn();
#endif


//==============================================================================
// 7.  RANGES::DATA
//==============================================================================

namespace data_fn
{
    /**
     * @brief Gives an array's first element's address. The overload taken
     *        first.
     *
     * @param[in] _arr  the array.
     * @return the array, decayed to a pointer.
     */
    template<typename T,
             std::size_t N>
    RE_STD_CONSTEXPR_INLINE
    T*
    impl(
        T (&_arr)[N],
        internal::priority<3>
    ) RE_STD_NOEXCEPT
    {
        return _arr + 0;
    }

    /**
     * @brief Gives the range's own data(). Taken where the range has one and is
     *        not an array.
     *
     * @param[in] _r  the range.
     * @return _r.data().
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    auto
    impl(
        R&& _r,
        internal::priority<2>
    ) -> decltype(static_cast<R&&>(_r).data())
    {
        return static_cast<R&&>(_r).data();
    }

    /**
     * @brief Gives the address of the range's first element, through its begin.
     *        Taken last.
     *
     * @param[in] _r  the range.
     * @return &*ranges::begin(_r).
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    auto
    impl(
        R&& _r,
        internal::priority<1>
    ) -> decltype(&(*ranges::begin(_r)))
    {
        return &(*ranges::begin(_r));
    }

    // fn
    //   struct: the function object behind ranges::data.
    struct fn
    {
        /**
         * @brief Returns the address of the range's elements, as ranges::data
         *        does: the first of the overloads below that applies.
         *
         * @param[in] _r  the range.
         * @return a pointer to the first element.
         */
        template<typename R>
        RE_STD_CONSTEXPR_INLINE
        auto operator()(
            R&& _r
        ) const -> decltype(impl(static_cast<R&&>(_r), internal::priority<3>()))
        {
            return impl(static_cast<R&&>(_r),
                        internal::priority<3>());
        }
    };
}

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
inline RE_STD_CONSTEXPR data_fn::fn data = data_fn::fn();
#else
static RE_STD_CONSTEXPR data_fn::fn data = data_fn::fn();
#endif


//==============================================================================
// 8.  RANGES::CBEGIN  /  RANGES::CEND
//==============================================================================

namespace cbegin_fn
{
    // fn
    //   struct: the function object behind ranges::cbegin.
    struct fn
    {
        /**
         * @brief Returns the range's begin as a basic_const_iterator, as
         *        ranges::cbegin does.
         *
         * @param[in] _r  the range.
         * @return a const iterator to the first element.
         */
        template<typename R>
        RE_STD_CONSTEXPR_INLINE
        auto operator()(
            R&& _r
        ) const
            -> basic_const_iterator<
                  typename decay<decltype(ranges::begin(_r))>::type
               >
        {
            typedef basic_const_iterator<
                        typename decay<decltype(ranges::begin(_r))>::type
                    > result_t;

            return result_t(ranges::begin(_r));
        }
    };
}

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
inline RE_STD_CONSTEXPR cbegin_fn::fn cbegin = cbegin_fn::fn();
#else
static RE_STD_CONSTEXPR cbegin_fn::fn cbegin = cbegin_fn::fn();
#endif

namespace cend_fn
{
    // for common ranges (begin and end share a type), wrap end in
    // basic_const_iterator. For non-common, return the underlying
    // sentinel unchanged — basic_const_iterator's cross-comparison
    // handles the asymmetric compare.

    /**
     * @brief Gives the range's end as a basic_const_iterator, where its begin
     *        and end are one type.
     *
     * @param[in] _r  the range.
     * @return a const iterator at the end.
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    auto
    impl(
        R&& _r,
        internal::priority<2>
    )
        -> typename enable_if<
                is_same<
                    typename decay<decltype(ranges::begin(_r))>::type,
                    typename decay<decltype(ranges::end(_r))>::type
                >::value,
                basic_const_iterator<
                    typename decay<decltype(ranges::end(_r))>::type
                >
            >::type
    {
        typedef basic_const_iterator<
                    typename decay<decltype(ranges::end(_r))>::type
                > result_t;

        return result_t(ranges::end(_r));
    }

    /**
     * @brief Gives the range's sentinel itself, where its begin and end differ
     *        in type: basic_const_iterator compares with it.
     *
     * @param[in] _r  the range.
     * @return ranges::end(_r).
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    auto
    impl(
        R&& _r,
        internal::priority<1>
    )
        -> typename enable_if<
                !is_same<
                    typename decay<decltype(ranges::begin(_r))>::type,
                    typename decay<decltype(ranges::end(_r))>::type
                >::value,
                typename decay<decltype(ranges::end(_r))>::type
            >::type
    {
        return ranges::end(_r);
    }

    // fn
    //   struct: the function object behind ranges::cend.
    struct fn
    {
        /**
         * @brief Returns the end that matches ranges::cbegin, as ranges::cend
         *        does.
         *
         * @param[in] _r  the range.
         * @return a const iterator, or the sentinel itself.
         */
        template<typename R>
        RE_STD_CONSTEXPR_INLINE
        auto operator()(
            R&& _r
        ) const -> decltype(impl(static_cast<R&&>(_r), internal::priority<2>()))
        {
            return impl(static_cast<R&&>(_r),
                        internal::priority<2>());
        }
    };
}

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
inline RE_STD_CONSTEXPR cend_fn::fn cend = cend_fn::fn();
#else
static RE_STD_CONSTEXPR cend_fn::fn cend = cend_fn::fn();
#endif


//==============================================================================
// 9.  RANGES::RBEGIN  /  RANGES::REND
//==============================================================================

namespace rbegin_fn
{
    // the poison pill, as in begin_fn
    void rbegin() = delete;

    /**
     * @brief Gives the range's own rbegin(). The overload taken first.
     *
     * @param[in] _r  the range.
     * @return _r.rbegin().
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    auto
    impl(
        R&& _r,
        internal::priority<3>
    ) -> decltype(static_cast<R&&>(_r).rbegin())
    {
        return static_cast<R&&>(_r).rbegin();
    }

    /**
     * @brief Gives the rbegin() argument-dependent lookup finds for the range.
     *
     * @param[in] _r  the range.
     * @return rbegin(_r).
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    auto
    impl(
        R&& _r,
        internal::priority<2>
    ) -> decltype(rbegin(static_cast<R&&>(_r)))
    {
        return rbegin(static_cast<R&&>(_r));
    }

    /**
     * @brief Gives a reverse_iterator over the range's end. Taken last.
     *
     * @param[in] _r  the range.
     * @return a reverse_iterator at the last element.
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    auto
    impl(
        R&& _r,
        internal::priority<1>
    ) -> reverse_iterator<typename decay<decltype(ranges::end(_r))>::type>
    {
        typedef reverse_iterator<
                    typename decay<decltype(ranges::end(_r))>::type
                > rev_t;

        return rev_t(ranges::end(_r));
    }

    // fn
    //   struct: the function object behind ranges::rbegin.
    struct fn
    {
        /**
         * @brief Returns the start of the range walked backwards, as
         *        ranges::rbegin does: the first of the overloads below that
         *        applies.
         *
         * @param[in] _r  the range.
         * @return a reverse iterator to its last element.
         */
        template<typename R>
        RE_STD_CONSTEXPR_INLINE
        auto operator()(
            R&& _r
        ) const -> decltype(impl(static_cast<R&&>(_r), internal::priority<3>()))
        {
            return impl(static_cast<R&&>(_r),
                        internal::priority<3>());
        }
    };
}

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
inline RE_STD_CONSTEXPR rbegin_fn::fn rbegin = rbegin_fn::fn();
#else
static RE_STD_CONSTEXPR rbegin_fn::fn rbegin = rbegin_fn::fn();
#endif

namespace rend_fn
{
    // the poison pill, as in begin_fn
    void rend() = delete;

    /**
     * @brief Gives the range's own rend(). The overload taken first.
     *
     * @param[in] _r  the range.
     * @return _r.rend().
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    auto
    impl(
        R&& _r,
        internal::priority<3>
    ) -> decltype(static_cast<R&&>(_r).rend())
    {
        return static_cast<R&&>(_r).rend();
    }

    /**
     * @brief Gives the rend() argument-dependent lookup finds for the range.
     *
     * @param[in] _r  the range.
     * @return rend(_r).
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    auto
    impl(
        R&& _r,
        internal::priority<2>
    ) -> decltype(rend(static_cast<R&&>(_r)))
    {
        return rend(static_cast<R&&>(_r));
    }

    /**
     * @brief Gives a reverse_iterator over the range's begin. Taken last.
     *
     * @param[in] _r  the range.
     * @return a reverse_iterator before the first element.
     */
    template<typename R>
    RE_STD_CONSTEXPR_INLINE
    auto
    impl(
        R&& _r,
        internal::priority<1>
    ) -> reverse_iterator<typename decay<decltype(ranges::begin(_r))>::type>
    {
        typedef reverse_iterator<
                    typename decay<decltype(ranges::begin(_r))>::type
                > rev_t;

        return rev_t(ranges::begin(_r));
    }

    // fn
    //   struct: the function object behind ranges::rend.
    struct fn
    {
        /**
         * @brief Returns the end of the range walked backwards, as ranges::rend
         *        does: the first of the overloads below that applies.
         *
         * @param[in] _r  the range.
         * @return a reverse iterator before its first element.
         */
        template<typename R>
        RE_STD_CONSTEXPR_INLINE
        auto operator()(
            R&& _r
        ) const -> decltype(impl(static_cast<R&&>(_r), internal::priority<3>()))
        {
            return impl(static_cast<R&&>(_r),
                        internal::priority<3>());
        }
    };
}

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
inline RE_STD_CONSTEXPR rend_fn::fn rend = rend_fn::fn();
#else
static RE_STD_CONSTEXPR rend_fn::fn rend = rend_fn::fn();
#endif


//==============================================================================
// 10.  RANGES::CRBEGIN  /  RANGES::CREND  /  RANGES::CDATA
//==============================================================================

namespace crbegin_fn
{
    // fn
    //   struct: the function object behind ranges::crbegin.
    struct fn
    {
        /**
         * @brief Returns ranges::rbegin of the range as a basic_const_iterator,
         *        as ranges::crbegin does.
         *
         * @param[in] _r  the range.
         * @return a const reverse iterator to the last element.
         */
        template<typename R>
        RE_STD_CONSTEXPR_INLINE
        auto operator()(
            R&& _r
        ) const
            -> basic_const_iterator<
                   typename decay<decltype(ranges::rbegin(_r))>::type
               >
        {
            typedef basic_const_iterator<
                        typename decay<decltype(ranges::rbegin(_r))>::type
                    > result_t;

            return result_t(ranges::rbegin(_r));
        }
    };
}

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
inline RE_STD_CONSTEXPR crbegin_fn::fn crbegin = crbegin_fn::fn();
#else
static RE_STD_CONSTEXPR crbegin_fn::fn crbegin = crbegin_fn::fn();
#endif

namespace crend_fn
{
    // fn
    //   struct: the function object behind ranges::crend.
    struct fn
    {
        /**
         * @brief Returns ranges::rend of the range as a basic_const_iterator,
         *        as ranges::crend does.
         *
         * @param[in] _r  the range.
         * @return a const reverse iterator before the first element.
         */
        template<typename R>
        RE_STD_CONSTEXPR_INLINE
        auto operator()(
            R&& _r
        ) const
            -> basic_const_iterator<
                   typename decay<decltype(ranges::rend(_r))>::type
               >
        {
            typedef basic_const_iterator<
                        typename decay<decltype(ranges::rend(_r))>::type
                    > result_t;

            return result_t(ranges::rend(_r));
        }
    };
}

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
inline RE_STD_CONSTEXPR crend_fn::fn crend = crend_fn::fn();
#else
static RE_STD_CONSTEXPR crend_fn::fn crend = crend_fn::fn();
#endif

namespace cdata_fn
{
    // fn
    //   struct: the function object behind ranges::cdata.
    struct fn
    {
        /**
         * @brief Returns ranges::data of the range as a pointer to const, as
         *        ranges::cdata does.
         *
         * @param[in] _r  the range.
         * @return a const pointer to the first element.
         */
        template<typename R>
        RE_STD_CONSTEXPR_INLINE
        auto operator()(
            R&& _r
        ) const
            -> typename add_pointer<
                   typename add_const<
                       typename remove_pointer<
                           typename decay<decltype(ranges::data(_r))>::type
                       >::type
                   >::type
               >::type
        {
            typedef typename add_pointer<
                typename add_const<
                    typename remove_pointer<
                        typename decay<decltype(ranges::data(_r))>::type
                    >::type
                >::type
            >::type result_t;

            return static_cast<result_t>(ranges::data(_r));
        }
    };
}

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
inline RE_STD_CONSTEXPR cdata_fn::fn cdata = cdata_fn::fn();
#else
static RE_STD_CONSTEXPR cdata_fn::fn cdata = cdata_fn::fn();
#endif

}  // namespace ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_ACCESS_HPP
