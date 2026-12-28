/*******************************************************************************
* djinterp [re_std]                                            ranges_access.hpp
*
* ranges::begin, end, rbegin, rend, size, ssize, empty, data and reserve_hint:
*   Function objects that find what a range says of itself, as std's do: by a
* member, by a function in its namespace, or by what else it has. An array has
* them all. What gives an iterator does so for a range that outlives the call
* alone: an lvalue, or one whose iterators are good without it.
*   They cannot be found by a type's namespace, and are not the function
* templates re_std::begin and its kin, which take whatever has a member of the
* name.
*   ranges::cbegin and the others that look at a range as a const one are in
* ranges_const_access.hpp.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::begin and the others, part of
* re_std's <ranges>, and of <iterator>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/ranges_access.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.10
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT IS LOOKED FOR
    ------------------
2.  BEGIN AND END
    -------------
3.  SIZE, EMPTY AND DATA
    --------------------
4.  THE OBJECTS
    -----------
*/

#ifndef RE_STD_RANGES_ACCESS_HPP
#define RE_STD_RANGES_ACCESS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t, ptrdiff_t
// re_std
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/iterator_checks.hpp"   // is_any_iterator, is_sentinel_for
#include "../iterator/reverse_iterator.hpp"  // reverse_iterator
#include "../memory/to_address.hpp"          // to_address
#include "../type_traits/type_traits.hpp"    // decay, enable_if, is_...
#include "../utility/declval.hpp"            // declval
#include "./disable_sized_range.hpp"         // is_size_disabled
#include "./enable_borrowed_range.hpp"       // is_borrowing


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  WHAT IS LOOKED FOR
//==============================================================================

    // access_level
    //   struct: one of several ways to answer, the greater first.
    template<int Level>
    struct access_level
        : access_level<Level - 1>
    {};

    // access_level<0>
    //   struct: the last one.
    template<>
    struct access_level<0>
    {};

    // is_borrowed_access
    //   trait: whether what is asked of a Range is good for longer than the
    // call: where it is an lvalue, or a range whose iterators outlive it.
    template<typename Range>
    struct is_borrowed_access
        : integral_constant<bool,
              ( (is_lvalue_reference<Range>::value) ||
                (is_borrowing<typename remove_cv<Range>::type>::value) )>
    {};

    // is_looked_up
    //   trait: whether functions are looked for by a type's namespace: for a
    // class, a union or an enumeration, and no pointer to one.
    template<typename Type,
             typename Bare = typename remove_reference<Type>::type>
    struct is_looked_up
        : integral_constant<bool,
              ( (is_class<Bare>::value)  ||
                (is_union<Bare>::value)  ||
                (is_enum<Bare>::value) )>
    {};

    // is_kept_quietly
    //   trait: whether what a call gives is kept without a throw: where it is
    // an object it is the one that is kept; where it is a reference it is
    // copied.
    template<typename Given>
    struct is_kept_quietly
        : disjunction<
              negation<is_reference<Given> >,
              is_nothrow_constructible<typename decay<Given>::type, Given> >
    {};

    // iterator_answered
    //   type: an Iter, if it is an iterator.
    template<typename Iter>
    using iterator_answered = typename enable_if<
        is_any_iterator<typename decay<Iter>::type>::value,
        typename decay<Iter>::type>::type;

    // sentinel_answered
    //   type: a Sent, if it is a sentinel for an Iter.
    template<typename Sent,
             typename Iter>
    using sentinel_answered = typename enable_if<
        is_sentinel_for<typename decay<Sent>::type, Iter>::value,
        typename decay<Sent>::type>::type;

    // size_answered
    //   type: a Size, if it is an integer's type.
    template<typename Size>
    using size_answered = typename enable_if<
        ( (is_integral<typename decay<Size>::type>::value) &&
          (!is_same<typename decay<Size>::type, bool>::value) ),
        typename decay<Size>::type>::type;

namespace access_begin_found
{

    // a function of this name that is found by its place alone is no answer
    template<typename Type>
    void begin(Type&, access_level<0>) = delete;

    // found
    //   type: what the begin that a Range's namespace has gives.
    template<typename Range>
    using found = decltype(begin(re_std::declval<Range&>()));

    /**
     * @brief Calls the begin that is found.
     *
     * @param[in] _range  the range.
     * @return what it gives.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_INLINE
    auto
    call(
        Range& _range
    ) noexcept(noexcept(begin(_range)))
        -> found<Range>
    {
        return begin(_range);
    }

}  // access_begin_found

namespace access_end_found
{

    // a function of this name that is found by its place alone is no answer
    template<typename Type>
    void end(Type&, access_level<0>) = delete;

    // found
    //   type: what the end that a Range's namespace has gives.
    template<typename Range>
    using found = decltype(end(re_std::declval<Range&>()));

    /**
     * @brief Calls the end that is found.
     *
     * @param[in] _range  the range.
     * @return what it gives.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_INLINE
    auto
    call(
        Range& _range
    ) noexcept(noexcept(end(_range)))
        -> found<Range>
    {
        return end(_range);
    }

}  // access_end_found

namespace access_rbegin_found
{

    // a function of this name that is found by its place alone is no answer
    template<typename Type>
    void rbegin(Type&, access_level<0>) = delete;

    // found
    //   type: what the rbegin that a Range's namespace has gives.
    template<typename Range>
    using found = decltype(rbegin(re_std::declval<Range&>()));

    /**
     * @brief Calls the rbegin that is found.
     *
     * @param[in] _range  the range.
     * @return what it gives.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_INLINE
    auto
    call(
        Range& _range
    ) noexcept(noexcept(rbegin(_range)))
        -> found<Range>
    {
        return rbegin(_range);
    }

}  // access_rbegin_found

namespace access_rend_found
{

    // a function of this name that is found by its place alone is no answer
    template<typename Type>
    void rend(Type&, access_level<0>) = delete;

    // found
    //   type: what the rend that a Range's namespace has gives.
    template<typename Range>
    using found = decltype(rend(re_std::declval<Range&>()));

    /**
     * @brief Calls the rend that is found.
     *
     * @param[in] _range  the range.
     * @return what it gives.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_INLINE
    auto
    call(
        Range& _range
    ) noexcept(noexcept(rend(_range)))
        -> found<Range>
    {
        return rend(_range);
    }

}  // access_rend_found

namespace access_size_found
{

    // a function of this name that is found by its place alone is no answer
    template<typename Type>
    void size(Type&, access_level<0>) = delete;

    // found
    //   type: what the size that a Range's namespace has gives.
    template<typename Range>
    using found = decltype(size(re_std::declval<Range&>()));

    /**
     * @brief Calls the size that is found.
     *
     * @param[in] _range  the range.
     * @return what it gives.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_INLINE
    auto
    call(
        Range& _range
    ) noexcept(noexcept(size(_range)))
        -> found<Range>
    {
        return size(_range);
    }

}  // access_size_found

namespace access_reserve_hint_found
{

    // a function of this name that is found by its place alone is no answer
    template<typename Type>
    void reserve_hint(Type&, access_level<0>) = delete;

    // found
    //   type: what the reserve_hint that a Range's namespace has gives.
    template<typename Range>
    using found = decltype(reserve_hint(re_std::declval<Range&>()));

    /**
     * @brief Calls the reserve_hint that is found.
     *
     * @param[in] _range  the range.
     * @return what it gives.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_INLINE
    auto
    call(
        Range& _range
    ) noexcept(noexcept(reserve_hint(_range)))
        -> found<Range>
    {
        return reserve_hint(_range);
    }

}  // access_reserve_hint_found


//==============================================================================
// 2.  BEGIN AND END
//==============================================================================

    // access_begin
    //   struct: ranges::begin.
    struct access_begin
    {
    private:
        /**
         * @brief The first element of an array.
         *
         * @param[in] _range  the range.
         * @return a pointer to it.
         */
        template<typename    Type,
                 std::size_t Extent>
        static RE_STD_CONSTEXPR
        auto
        way(
            Type (&_range)[Extent],
            access_level<3>
        ) RE_STD_NOEXCEPT
            -> Type*
        {
            return _range + 0;
        }

        /**
         * @brief The first element of an array without a bound.
         *
         * @param[in] _range  the range.
         * @return a pointer to it.
         */
        template<typename Array,
                 typename enable_if<
                     ( (is_array<Array>::value) &&
                       (extent<Array>::value == 0) ),
                     int>::type = 0>
        static RE_STD_CONSTEXPR
        auto
        way(
            Array& _range,
            access_level<3>
        ) RE_STD_NOEXCEPT
            -> typename remove_extent<Array>::type*
        {
            return _range + 0;
        }

        /**
         * @brief By the range's own begin.
         *
         * @param[in] _range  the range.
         * @return an iterator.
         */
        template<typename Range,
                 typename enable_if<!is_array<Range>::value,
                                    int>::type = 0>
        static RE_STD_CONSTEXPR
        auto
        way(
            Range& _range,
            access_level<2>
        ) noexcept(
            ( (noexcept(_range.begin())) &&
              (is_kept_quietly<decltype(_range.begin())>::value) ))
            -> iterator_answered<decltype(_range.begin())>
        {
            return _range.begin();
        }

        /**
         * @brief By the begin that is found by the range's namespace.
         *
         * @param[in] _range  the range.
         * @return an iterator.
         */
        template<typename Range,
                 typename enable_if<is_looked_up<Range>::value,
                                    int>::type = 0>
        static RE_STD_CONSTEXPR
        auto
        way(
            Range& _range,
            access_level<1>
        ) noexcept(
            ( (noexcept(access_begin_found::call(_range))) &&
              (is_kept_quietly<
                  decltype(access_begin_found::call(_range))>::value) ))
            -> iterator_answered<access_begin_found::found<Range> >
        {
            return access_begin_found::call(_range);
        }

    public:
        /**
         * @brief Gives an iterator to the first element of a range.
         *
         * @param[in] _range  the range.
         * @return the iterator.
         */
        template<typename Range,
                 typename enable_if<is_borrowed_access<Range>::value,
                                    int>::type = 0>
        RE_STD_CONSTEXPR
        auto
        operator()(
            Range&& _range
        ) const noexcept(noexcept(way(_range, access_level<3>())))
            -> decltype(way(_range, access_level<3>()))
        {
            return way(_range,
                       access_level<3>());
        }
    };

    // access_end
    //   struct: ranges::end.
    struct access_end
    {
    private:
        /**
         * @brief The end of an array.
         *
         * @param[in] _range  the range.
         * @return a pointer past its last element.
         */
        template<typename    Type,
                 std::size_t Extent>
        static RE_STD_CONSTEXPR
        auto
        way(
            Type (&_range)[Extent],
            access_level<3>
        ) RE_STD_NOEXCEPT
            -> Type*
        {
            return _range + Extent;
        }

        /**
         * @brief By the range's own end.
         *
         * @param[in] _range  the range.
         * @return a sentinel.
         */
        template<typename Range,
                 typename enable_if<!is_array<Range>::value,
                                    int>::type = 0>
        static RE_STD_CONSTEXPR
        auto
        way(
            Range& _range,
            access_level<2>
        ) noexcept(
            ( (noexcept(_range.end())) &&
              (is_kept_quietly<decltype(_range.end())>::value) ))
            -> sentinel_answered<
                   decltype(_range.end()),
                   decltype(access_begin()(_range))>
        {
            return _range.end();
        }

        /**
         * @brief By the end that is found by the range's namespace.
         *
         * @param[in] _range  the range.
         * @return a sentinel.
         */
        template<typename Range,
                 typename enable_if<is_looked_up<Range>::value,
                                    int>::type = 0>
        static RE_STD_CONSTEXPR
        auto
        way(
            Range& _range,
            access_level<1>
        ) noexcept(
            ( (noexcept(access_end_found::call(_range))) &&
              (is_kept_quietly<
                  decltype(access_end_found::call(_range))>::value) ))
            -> sentinel_answered<
                   access_end_found::found<Range>,
                   decltype(access_begin()(_range))>
        {
            return access_end_found::call(_range);
        }

    public:
        /**
         * @brief Gives the end of a range.
         *
         * @param[in] _range  the range.
         * @return an iterator, or a sentinel for one.
         */
        template<typename Range,
                 typename enable_if<is_borrowed_access<Range>::value,
                                    int>::type = 0>
        RE_STD_CONSTEXPR
        auto
        operator()(
            Range&& _range
        ) const noexcept(noexcept(way(_range, access_level<3>())))
            -> decltype(way(_range, access_level<3>()))
        {
            return way(_range,
                       access_level<3>());
        }
    };

    // access_reversed
    //   type: a reverse_iterator, for a range that has an end of its iterators'
    // own type, which go backwards.
    template<typename Range,
             typename Iter = decltype(access_begin()(
                 re_std::declval<Range&>())),
             typename Sent = decltype(access_end()(
                 re_std::declval<Range&>()))>
    using access_reversed = typename enable_if<
        ( (is_same<Iter, Sent>::value) &&
          (is_bidirectional_iterator<Iter>::value) ),
        reverse_iterator<Iter> >::type;

    // access_rbegin
    //   struct: ranges::rbegin.
    struct access_rbegin
    {
    private:
        /**
         * @brief By the range's own rbegin.
         *
         * @param[in] _range  the range.
         * @return an iterator.
         */
        template<typename Range,
                 typename enable_if<!is_array<Range>::value,
                                    int>::type = 0>
        static RE_STD_CONSTEXPR
        auto
        way(
            Range& _range,
            access_level<3>
        ) noexcept(
            ( (noexcept(_range.rbegin())) &&
              (is_kept_quietly<decltype(_range.rbegin())>::value) ))
            -> iterator_answered<decltype(_range.rbegin())>
        {
            return _range.rbegin();
        }

        /**
         * @brief By the rbegin that is found by the range's namespace.
         *
         * @param[in] _range  the range.
         * @return an iterator.
         */
        template<typename Range,
                 typename enable_if<is_looked_up<Range>::value,
                                    int>::type = 0>
        static RE_STD_CONSTEXPR
        auto
        way(
            Range& _range,
            access_level<2>
        ) noexcept(
            ( (noexcept(access_rbegin_found::call(_range))) &&
              (is_kept_quietly<
                  decltype(access_rbegin_found::call(_range))>::value) ))
            -> iterator_answered<access_rbegin_found::found<Range> >
        {
            return access_rbegin_found::call(_range);
        }

        /**
         * @brief By going backwards from its end.
         *
         * @param[in] _range  the range.
         * @return an iterator.
         */
        template<typename Range>
        static RE_STD_CONSTEXPR
        auto
        way(
            Range& _range,
            access_level<1>
        ) noexcept(noexcept(access_reversed<Range>(access_end()(_range))))
            -> access_reversed<Range>
        {
            return access_reversed<Range>(access_end()(_range));
        }

    public:
        /**
         * @brief Gives an iterator to the last element of a range, that goes
         *        backwards.
         *
         * @param[in] _range  the range.
         * @return the iterator.
         */
        template<typename Range,
                 typename enable_if<is_borrowed_access<Range>::value,
                                    int>::type = 0>
        RE_STD_CONSTEXPR
        auto
        operator()(
            Range&& _range
        ) const noexcept(noexcept(way(_range, access_level<3>())))
            -> decltype(way(_range, access_level<3>()))
        {
            return way(_range,
                       access_level<3>());
        }
    };

    // access_rend
    //   struct: ranges::rend.
    struct access_rend
    {
    private:
        /**
         * @brief By the range's own rend.
         *
         * @param[in] _range  the range.
         * @return a sentinel.
         */
        template<typename Range,
                 typename enable_if<!is_array<Range>::value,
                                    int>::type = 0>
        static RE_STD_CONSTEXPR
        auto
        way(
            Range& _range,
            access_level<3>
        ) noexcept(
            ( (noexcept(_range.rend())) &&
              (is_kept_quietly<decltype(_range.rend())>::value) ))
            -> sentinel_answered<
                   decltype(_range.rend()),
                   decltype(access_rbegin()(_range))>
        {
            return _range.rend();
        }

        /**
         * @brief By the rend that is found by the range's namespace.
         *
         * @param[in] _range  the range.
         * @return a sentinel.
         */
        template<typename Range,
                 typename enable_if<is_looked_up<Range>::value,
                                    int>::type = 0>
        static RE_STD_CONSTEXPR
        auto
        way(
            Range& _range,
            access_level<2>
        ) noexcept(
            ( (noexcept(access_rend_found::call(_range))) &&
              (is_kept_quietly<
                  decltype(access_rend_found::call(_range))>::value) ))
            -> sentinel_answered<
                   access_rend_found::found<Range>,
                   decltype(access_rbegin()(_range))>
        {
            return access_rend_found::call(_range);
        }

        /**
         * @brief By going backwards to its first element.
         *
         * @param[in] _range  the range.
         * @return a sentinel.
         */
        template<typename Range>
        static RE_STD_CONSTEXPR
        auto
        way(
            Range& _range,
            access_level<1>
        ) noexcept(noexcept(access_reversed<Range>(access_begin()(_range))))
            -> access_reversed<Range>
        {
            return access_reversed<Range>(access_begin()(_range));
        }

    public:
        /**
         * @brief Gives the end of a range that is gone through backwards.
         *
         * @param[in] _range  the range.
         * @return an iterator, or a sentinel for one.
         */
        template<typename Range,
                 typename enable_if<is_borrowed_access<Range>::value,
                                    int>::type = 0>
        RE_STD_CONSTEXPR
        auto
        operator()(
            Range&& _range
        ) const noexcept(noexcept(way(_range, access_level<3>())))
            -> decltype(way(_range, access_level<3>()))
        {
            return way(_range,
                       access_level<3>());
        }
    };


//==============================================================================
// 3.  SIZE, EMPTY AND DATA
//==============================================================================

    // as_unsigned_size
    //   type: the unsigned type of a difference.
    template<typename Difference>
    using as_unsigned_size = typename make_unsigned<Difference>::type;

    // access_size
    //   struct: ranges::size.
    struct access_size
    {
    private:
        /**
         * @brief How many elements an array has.
         *
         * @return how many.
         */
        template<typename    Type,
                 std::size_t Extent>
        static RE_STD_CONSTEXPR
        auto
        way(
            Type (&)[Extent],
            access_level<4>
        ) RE_STD_NOEXCEPT
            -> std::size_t
        {
            return Extent;
        }

        /**
         * @brief By the range's own size.
         *
         * @param[in] _range  the range.
         * @return how many.
         */
        template<typename Range,
                 typename enable_if<
                     ( (!is_array<Range>::value) &&
                       (!is_size_disabled<
                            typename remove_cv<Range>::type>::value) ),
                     int>::type = 0>
        static RE_STD_CONSTEXPR
        auto
        way(
            Range& _range,
            access_level<3>
        ) noexcept(
            ( (noexcept(_range.size())) &&
              (is_kept_quietly<decltype(_range.size())>::value) ))
            -> size_answered<decltype(_range.size())>
        {
            return _range.size();
        }

        /**
         * @brief By the size that is found by the range's namespace.
         *
         * @param[in] _range  the range.
         * @return how many.
         */
        template<typename Range,
                 typename enable_if<
                     ( (is_looked_up<Range>::value) &&
                       (!is_size_disabled<
                            typename remove_cv<Range>::type>::value) ),
                     int>::type = 0>
        static RE_STD_CONSTEXPR
        auto
        way(
            Range& _range,
            access_level<2>
        ) noexcept(
            ( (noexcept(access_size_found::call(_range))) &&
              (is_kept_quietly<
                  decltype(access_size_found::call(_range))>::value) ))
            -> size_answered<access_size_found::found<Range> >
        {
            return access_size_found::call(_range);
        }

        /**
         * @brief By the distance from its begin to its end.
         *
         * @param[in] _range  the range.
         * @return how many.
         */
        template<typename Range,
                 typename Iter = decltype(access_begin()(
                     re_std::declval<Range&>())),
                 typename Sent = decltype(access_end()(
                     re_std::declval<Range&>())),
                 typename enable_if<
                     ( (is_forward_iterator<Iter>::value) &&
                       (is_sized_sentinel_for<Sent, Iter>::value) ),
                     int>::type = 0>
        static RE_STD_CONSTEXPR
        auto
        way(
            Range& _range,
            access_level<1>
        ) noexcept(noexcept(access_end()(_range) - access_begin()(_range)))
            -> as_unsigned_size<iter_difference_t<Iter> >
        {
            return static_cast<as_unsigned_size<iter_difference_t<Iter> > >(
                access_end()(_range) - access_begin()(_range));
        }

    public:
        /**
         * @brief Says how many elements a range has.
         *
         * @param[in] _range  the range.
         * @return how many.
         */
        template<typename Range>
        RE_STD_CONSTEXPR
        auto
        operator()(
            Range&& _range
        ) const noexcept(noexcept(way(_range, access_level<4>())))
            -> decltype(way(_range, access_level<4>()))
        {
            return way(_range,
                       access_level<4>());
        }
    };

    // as_signed_size
    //   type: the signed type of a size, ptrdiff_t at least.
    template<typename Size>
    using as_signed_size = typename conditional<
        (sizeof(typename make_signed<Size>::type) < sizeof(std::ptrdiff_t)),
        std::ptrdiff_t,
        typename make_signed<Size>::type>::type;

    // access_ssize
    //   struct: ranges::ssize.
    struct access_ssize
    {
        /**
         * @brief Says how many elements a range has, by a signed number.
         *
         * @param[in] _range  the range.
         * @return how many.
         */
        template<typename Range,
                 typename Size = decltype(access_size()(
                     re_std::declval<Range&>()))>
        RE_STD_CONSTEXPR
        as_signed_size<Size>
        operator()(
            Range&& _range
        ) const noexcept(noexcept(access_size()(_range)))
        {
            return static_cast<as_signed_size<Size> >(access_size()(_range));
        }
    };

    // access_empty
    //   struct: ranges::empty.
    struct access_empty
    {
    private:
        /**
         * @brief By the range's own empty.
         *
         * @param[in] _range  the range.
         * @return whether it has no element.
         */
        template<typename Range,
                 typename enable_if<!is_array<Range>::value,
                                    int>::type = 0>
        static RE_STD_CONSTEXPR
        auto
        way(
            Range& _range,
            access_level<3>
        ) noexcept(noexcept(static_cast<bool>(_range.empty())))
            -> decltype(static_cast<bool>(_range.empty()))
        {
            return static_cast<bool>(_range.empty());
        }

        /**
         * @brief By its size.
         *
         * @param[in] _range  the range.
         * @return whether it has no element.
         */
        template<typename Range>
        static RE_STD_CONSTEXPR
        auto
        way(
            Range& _range,
            access_level<2>
        ) noexcept(noexcept(access_size()(_range) == 0))
            -> decltype((access_size()(_range) == 0))
        {
            return (access_size()(_range) == 0);
        }

        /**
         * @brief By its begin and its end.
         *
         * @param[in] _range  the range.
         * @return whether it has no element.
         */
        template<typename Range>
        static RE_STD_CONSTEXPR
        auto
        way(
            Range& _range,
            access_level<1>
        ) noexcept(
            noexcept(static_cast<bool>(access_begin()(_range) ==
                                           access_end()(_range))))
            -> typename enable_if<
                   is_forward_iterator<
                       decltype(access_begin()(_range))>::value,
                   decltype(static_cast<bool>(
                       access_begin()(_range) ==
                       access_end()(_range)))>::type
        {
            return static_cast<bool>(access_begin()(_range) ==
                                     access_end()(_range));
        }

    public:
        /**
         * @brief Says whether a range has no element.
         *
         * @param[in] _range  the range.
         * @return true if it has none.
         */
        template<typename Range>
        RE_STD_CONSTEXPR
        auto
        operator()(
            Range&& _range
        ) const noexcept(noexcept(way(_range, access_level<3>())))
            -> decltype(way(_range, access_level<3>()))
        {
            return way(_range,
                       access_level<3>());
        }
    };

    // pointer_answered
    //   type: a Pointer, if it is a pointer to an object.
    template<typename Pointer>
    using pointer_answered = typename enable_if<
        ( (is_pointer<typename decay<Pointer>::type>::value) &&
          (is_object<typename remove_pointer<
               typename decay<Pointer>::type>::type>::value) ),
        typename decay<Pointer>::type>::type;

    // access_data
    //   struct: ranges::data.
    struct access_data
    {
    private:
        /**
         * @brief By the range's own data.
         *
         * @param[in] _range  the range.
         * @return a pointer.
         */
        template<typename Range,
                 typename enable_if<!is_array<Range>::value,
                                    int>::type = 0>
        static RE_STD_CONSTEXPR
        auto
        way(
            Range& _range,
            access_level<3>
        ) noexcept(
            ( (noexcept(_range.data())) &&
              (is_kept_quietly<decltype(_range.data())>::value) ))
            -> pointer_answered<decltype(_range.data())>
        {
            return _range.data();
        }

        /**
         * @brief By its begin, for elements in one piece.
         *
         * @param[in] _range  the range.
         * @return a pointer.
         */
        template<typename Range,
                 typename Iter = decltype(access_begin()(
                     re_std::declval<Range&>())),
                 typename enable_if<is_contiguous_iterator<Iter>::value,
                                    int>::type = 0>
        static RE_STD_CONSTEXPR
        auto
        way(
            Range& _range,
            access_level<2>
        ) noexcept(noexcept(re_std::to_address(access_begin()(_range))))
            -> decltype(re_std::to_address(access_begin()(_range)))
        {
            return re_std::to_address(access_begin()(_range));
        }

    public:
        /**
         * @brief Gives a pointer to the elements of a range that has them in
         *        one piece.
         *
         * @param[in] _range  the range.
         * @return the pointer.
         */
        template<typename Range,
                 typename enable_if<is_borrowed_access<Range>::value,
                                    int>::type = 0>
        RE_STD_CONSTEXPR
        auto
        operator()(
            Range&& _range
        ) const noexcept(noexcept(way(_range, access_level<3>())))
            -> decltype(way(_range, access_level<3>()))
        {
            return way(_range,
                       access_level<3>());
        }
    };

    // access_reserve_hint
    //   struct: ranges::reserve_hint.
    struct access_reserve_hint
    {
    private:
        /**
         * @brief By its size.
         *
         * @param[in] _range  the range.
         * @return how many.
         */
        template<typename Range>
        static RE_STD_CONSTEXPR
        auto
        way(
            Range& _range,
            access_level<3>
        ) noexcept(noexcept(access_size()(_range)))
            -> decltype(access_size()(_range))
        {
            return access_size()(_range);
        }

        /**
         * @brief By the range's own reserve_hint.
         *
         * @param[in] _range  the range.
         * @return how many.
         */
        template<typename Range,
                 typename enable_if<!is_array<Range>::value,
                                    int>::type = 0>
        static RE_STD_CONSTEXPR
        auto
        way(
            Range& _range,
            access_level<2>
        ) noexcept(
            ( (noexcept(_range.reserve_hint())) &&
              (is_kept_quietly<decltype(_range.reserve_hint())>::value) ))
            -> size_answered<decltype(_range.reserve_hint())>
        {
            return _range.reserve_hint();
        }

        /**
         * @brief By the reserve_hint that is found by the range's namespace.
         *
         * @param[in] _range  the range.
         * @return how many.
         */
        template<typename Range,
                 typename enable_if<is_looked_up<Range>::value,
                                    int>::type = 0>
        static RE_STD_CONSTEXPR
        auto
        way(
            Range& _range,
            access_level<1>
        ) noexcept(
            ( (noexcept(access_reserve_hint_found::call(_range))) &&
              (is_kept_quietly<
                  decltype(access_reserve_hint_found::call(_range))>::value) ))
            -> size_answered<access_reserve_hint_found::found<Range> >
        {
            return access_reserve_hint_found::call(_range);
        }

    public:
        /**
         * @brief Says about how many elements a range has, for room to be made
         *        for them.
         *
         * @param[in] _range  the range.
         * @return about how many.
         */
        template<typename Range>
        RE_STD_CONSTEXPR
        auto
        operator()(
            Range&& _range
        ) const noexcept(noexcept(way(_range, access_level<3>())))
            -> decltype(way(_range, access_level<3>()))
        {
            return way(_range,
                       access_level<3>());
        }
    };

}  // internal


//==============================================================================
// 4.  THE OBJECTS
//==============================================================================

namespace ranges
{

inline namespace cpo
{

    // begin
    //   object: the first element of a range.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::access_begin begin{};

    // end
    //   object: the end of a range.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::access_end end{};

    // rbegin
    //   object: the last element of a range, to go backwards from.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::access_rbegin rbegin{};

    // rend
    //   object: the end of a range that is gone through backwards.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::access_rend rend{};

    // size
    //   object: how many elements a range has.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::access_size size{};

    // ssize
    //   object: the same, by a signed number.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::access_ssize ssize{};

    // empty
    //   object: whether a range has no element.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::access_empty empty{};

    // data
    //   object: a pointer to the elements of a range in one piece.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::access_data data{};

    // reserve_hint
    //   object: about how many elements a range has.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::access_reserve_hint reserve_hint{};

}  // cpo

}  // ranges

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_ACCESS_HPP
