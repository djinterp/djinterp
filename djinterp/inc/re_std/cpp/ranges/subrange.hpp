/*******************************************************************************
* djinterp [re_std]                                                 subrange.hpp
*
* subrange:
*   A range of an iterator and an end, and of how many elements are between them
* where it is told and the two do not say. It is a view, a pair of the two,
* which a structured binding takes apart, and becomes a pair or a tuple.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::subrange, part of re_std's <ranges>;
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
* path:      /inc/re_std/cpp/ranges/subrange.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.10
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT IT IS MADE FROM
    --------------------
2.  SUBRANGE
    --------
3.  DEDUCTION GUIDES
    ----------------
4.  ITS PARTS
    ---------
*/

#ifndef RE_STD_RANGES_SUBRANGE_HPP
#define RE_STD_RANGES_SUBRANGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
#include <utility>  // std::tuple_size, std::tuple_element
// re_std
#include "../concepts/concept_traits.hpp"     // is_copyable
#include "../iterator/iter_difference_t.hpp"  // iter_difference_t
#include "../iterator/iterator_checks.hpp"    // is_sentinel_for and its kin
#include "../iterator/range_operations.hpp"   // ranges::advance
#include "../tuple/tuple_element.hpp"         // tuple_element
#include "../tuple/tuple_size.hpp"            // tuple_size
#include "../type_traits/type_traits.hpp"     // conjunction, is_...
#include "../utility/move.hpp"                // move
#include "../utility/pair.hpp"                // pair
#include "../utility/pair_param.hpp"          // pair_like
#include "./enable_borrowed_range.hpp"        // enable_borrowed_range
#include "./iterator_t.hpp"                   // iterator_t
#include "./range_checks.hpp"                 // is_range and its kin
#include "./range_difference_t.hpp"           // range_difference_t
#include "./ranges_access.hpp"                // ranges::begin, end, size
#include "./sentinel_t.hpp"                   // sentinel_t
#include "./subrange_kind.hpp"                // subrange_kind
#include "./view_interface.hpp"               // view_interface


namespace re_std
{

namespace ranges
{

template<typename      Iter,
         typename      Sent,
         subrange_kind Kind>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_any_iterator<Iter>::value)        &&
              (re_std::internal::is_sentinel_for<Sent, Iter>::value)  &&
              ( (Kind == subrange_kind::sized) ||
                (!re_std::internal::is_sized_sentinel_for<
                     Sent, Iter>::value) ))
#endif
class subrange;

}  // ranges

namespace internal
{


//==============================================================================
// 1.  WHAT IT IS MADE FROM
//==============================================================================

    // slices
    //   trait: whether a pointer to one class would become a pointer to another
    // that it derives from: then going on would step by the wrong size.
    template<typename From,
             typename To,
             bool     ArePointers = ( (is_pointer<From>::value) &&
                                      (is_pointer<To>::value) )>
    struct slices
        : false_type
    {};

    // slices<From, To, true>
    //   trait: asks of arrays of the two.
    template<typename From,
             typename To>
    struct slices<From, To, true>
        : negation<is_convertible<
              typename remove_pointer<From>::type(*)[],
              typename remove_pointer<To>::type(*)[]> >
    {};

    // converts_unsliced
    //   trait: whether a From becomes a To, and nothing is cut off.
    template<typename From,
             typename To>
    struct converts_unsliced
        : conjunction<
              is_convertible<From, To>,
              negation<slices<typename decay<From>::type,
                              typename decay<To>::type> > >
    {};

    // is_subrange
    //   trait: whether a type is a subrange: not here.
    template<typename Type>
    struct is_subrange
        : false_type
    {};

    // is_subrange<subrange<Iter, Sent, Kind>>
    //   trait: true.
    template<typename              Iter,
             typename              Sent,
             ranges::subrange_kind Kind>
    struct is_subrange<ranges::subrange<Iter, Sent, Kind> >
        : true_type
    {};

    // is_subrange_same
    //   trait: whether a type is a subrange of Iter and Sent itself: not here.
    template<typename Range,
             typename Iter,
             typename Sent>
    struct is_subrange_same
        : false_type
    {};

    // is_subrange_same<subrange<Iter, Sent, Kind>, Iter, Sent>
    //   trait: true.
    template<typename              Iter,
             typename              Sent,
             ranges::subrange_kind Kind>
    struct is_subrange_same<ranges::subrange<Iter, Sent, Kind>, Iter, Sent>
        : true_type
    {};

    // subrange_of
    //   trait: whether a subrange of Iter and Sent is made of a Range.
    template<typename Range,
             typename Iter,
             typename Sent,
             bool     IsOne = ( (is_borrowed_range<Range>::value) &&
                                (!is_subrange_same<
                                      typename remove_cvref<Range>::type,
                                      Iter,
                                      Sent>::value) )>
    struct subrange_of
        : false_type
    {};

    // subrange_of<Range, Iter, Sent, true>
    //   trait: asks of its iterator and its end.
    template<typename Range,
             typename Iter,
             typename Sent>
    struct subrange_of<Range, Iter, Sent, true>
        : conjunction<
              converts_unsliced<ranges::iterator_t<Range>, Iter>,
              is_convertible<ranges::sentinel_t<Range>, Sent> >
    {};

    // two_parts
    //   trait: the types of the two parts of an object, as first_type and
    // second_type: here re_std's tuple, array and complex.
    template<typename Pair,
             typename = void>
    struct two_parts
        : pair_like<Pair>
    {};

    // two_parts<Pair, enable_if<...>>
    //   trait: of what std has a tuple_size of 2 for: std's own among it.
    template<typename Pair>
    struct two_parts<
        Pair,
        typename enable_if<(std::tuple_size<Pair>::value == 2)>::type>
        : true_type
    {
        // first_type, second_type
        //   type: those of the two.
        typedef typename std::tuple_element<0, Pair>::type first_type;
        typedef typename std::tuple_element<1, Pair>::type second_type;
    };

    // two_parts<pair<First, Second>>
    //   trait: of re_std's pair.
    template<typename First,
             typename Second>
    struct two_parts<pair<First, Second>, void>
        : true_type
    {
        // first_type, second_type
        //   type: those of the two.
        typedef First  first_type;
        typedef Second second_type;
    };

    // subrange_pair
    //   trait: whether a subrange becomes a Pair, an object of two parts that
    // is no range: a pair or a tuple of re_std's or of std's.
    template<typename Pair,
             typename Iter,
             typename Sent,
             bool     IsPair = ( (two_parts<Pair>::value) &&
                                 (!is_range<Pair>::value) )>
    struct subrange_pair
        : false_type
    {};

    // subrange_pair<Pair, Iter, Sent, true>
    //   trait: asks of its parts.
    template<typename Pair,
             typename Iter,
             typename Sent>
    struct subrange_pair<Pair, Iter, Sent, true>
        : conjunction<
              is_constructible<Pair, const Iter&, const Sent&>,
              converts_unsliced<const Iter&,
                                typename two_parts<Pair>::first_type>,
              is_convertible<const Sent&,
                             typename two_parts<Pair>::second_type> >
    {};

    // subrange_count
    //   class: the count of a subrange whose iterators do not tell it.
    template<typename Count,
             bool     IsKept>
    class subrange_count
    {
    protected:
        subrange_count() = default;

        /**
         * @brief Keeps a count.
         *
         * @param[in] _count  the count.
         */
        RE_STD_CONSTEXPR explicit
        subrange_count(
            Count _count
        ) RE_STD_NOEXCEPT
            : m_count(_count)
        {}

        Count m_count = 0;
    };

    // subrange_count<Count, false>
    //   class: of one whose iterators do.
    template<typename Count>
    class subrange_count<Count, false>
    {
    protected:
        subrange_count() = default;

        /**
         * @brief Keeps nothing.
         */
        RE_STD_CONSTEXPR explicit
        subrange_count(
            Count
        ) RE_STD_NOEXCEPT
        {}
    };

}  // internal

namespace ranges
{


//==============================================================================
// 2.  SUBRANGE
//==============================================================================

// subrange
//   class: an iterator and the end of what it goes through, and how many that
// are where the two do not tell and Kind says that it is known.
template<typename      Iter,
         typename      Sent = Iter,
         subrange_kind Kind = ( re_std::internal::is_sized_sentinel_for<
                                    Sent, Iter>::value
                                ? subrange_kind::sized
                                : subrange_kind::unsized )>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_any_iterator<Iter>::value)        &&
              (re_std::internal::is_sentinel_for<Sent, Iter>::value)  &&
              ( (Kind == subrange_kind::sized) ||
                (!re_std::internal::is_sized_sentinel_for<
                     Sent, Iter>::value) ))
#endif
class subrange
    : public view_interface<subrange<Iter, Sent, Kind> >,
      private re_std::internal::subrange_count<
          typename make_unsigned<iter_difference_t<Iter> >::type,
          ( (Kind == subrange_kind::sized) &&
            (!re_std::internal::is_sized_sentinel_for<Sent, Iter>::value) )>
{
    static_assert( ( (re_std::internal::is_any_iterator<Iter>::value) &&
                     (re_std::internal::is_sentinel_for<Sent, Iter>::value) ),
        "re_std::ranges::subrange<Iter, Sent>: Iter is an iterator, and Sent "
        "an end for it");

    static_assert( ( (Kind == subrange_kind::sized) ||
                     (!re_std::internal::is_sized_sentinel_for<
                          Sent, Iter>::value) ),
        "re_std::ranges::subrange: two that tell their distance make a sized "
        "one");

    // count
    //   type: the type of a size.
    typedef typename make_unsigned<iter_difference_t<Iter> >::type count;

    // keeps_count
    //   type: whether it has to be told the size, and keeps it.
    typedef integral_constant<bool,
        ( (Kind == subrange_kind::sized) &&
          (!re_std::internal::is_sized_sentinel_for<Sent, Iter>::value) )>
        keeps_count;

    // counter
    //   type: what keeps it.
    typedef re_std::internal::subrange_count<count, keeps_count::value> counter;

public:
    subrange() = default;

    /**
     * @brief Makes one of an iterator and an end.
     *
     * @param[in] _begin  the iterator.
     * @param[in] _end    the end.
     */
    template<typename Given,
             typename Keeps = keeps_count,
             typename enable_if<
                 ( (!Keeps::value) &&
                   (re_std::internal::converts_unsliced<Given, Iter>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    subrange(
        Given _begin,
        Sent  _end
    )
        : m_begin(re_std::move(_begin)),
          m_end(re_std::move(_end))
    {}

    /**
     * @brief Makes one of an iterator, an end, and how many are between them.
     *
     * @param[in] _begin  the iterator.
     * @param[in] _end    the end.
     * @param[in] _count  how many.
     */
    template<typename Given,
             subrange_kind Known = Kind,
             typename enable_if<
                 ( (Known == subrange_kind::sized) &&
                   (re_std::internal::converts_unsliced<Given, Iter>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    subrange(
        Given _begin,
        Sent  _end,
        count _count
    )
        : counter(_count),
          m_begin(re_std::move(_begin)),
          m_end(re_std::move(_end))
    {}

    /**
     * @brief Makes one of a range that outlives the call, or whose iterators
     *        do.
     *
     * @param[in] _range  the range.
     */
    template<typename Range,
             typename enable_if<
                 ( (re_std::internal::subrange_of<Range, Iter, Sent>::value) &&
                   ( (!keeps_count::value) ||
                     (re_std::internal::is_sized_range<Range>::value) ) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    subrange(
        Range&& _range
    )
        : subrange(_range, keeps_count())
    {}

    /**
     * @brief Makes one of such a range, and how many elements it has.
     *
     * @param[in] _range  the range.
     * @param[in] _count  how many.
     */
    template<typename Range,
             subrange_kind Known = Kind,
             typename enable_if<
                 ( (Known == subrange_kind::sized) &&
                   (re_std::internal::subrange_of<Range, Iter, Sent>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    subrange(
        Range&& _range,
        count   _count
    )
        : subrange(ranges::begin(_range), ranges::end(_range), _count)
    {}

    /**
     * @brief Gives the two as a pair.
     *
     * @return the iterator and the end.
     */
    template<typename Pair,
             typename enable_if<
                 ( (!is_same<Pair, subrange>::value) &&
                   (re_std::internal::subrange_pair<Pair, Iter, Sent>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    operator Pair() const
    {
        return Pair(m_begin, m_end);
    }

    /**
     * @brief Gives the iterator.
     *
     * @return a copy of it.
     */
    template<typename Given = Iter,
             typename enable_if<
                 re_std::internal::is_copyable<Given>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    Given
    begin() const
    {
        return m_begin;
    }

    /**
     * @brief Gives the iterator, moved, where it cannot be copied.
     *
     * @return the iterator.
     */
    template<typename Given = Iter,
             typename enable_if<
                 !re_std::internal::is_copyable<Given>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    Given
    begin()
    {
        return re_std::move(m_begin);
    }

    /**
     * @brief Gives the end.
     *
     * @return a copy of it.
     */
    RE_STD_CONSTEXPR
    Sent
    end() const
    {
        return m_end;
    }

    /**
     * @brief Says whether there is no element.
     *
     * @return true if there is none.
     */
    RE_STD_CONSTEXPR
    bool
    empty() const
    {
        return static_cast<bool>(m_begin == m_end);
    }

    /**
     * @brief Says how many elements there are.
     *
     * @return how many.
     */
    template<subrange_kind Known = Kind,
             typename enable_if<(Known == subrange_kind::sized),
                                int>::type = 0>
    RE_STD_CONSTEXPR
    count
    size() const
    {
        return size_by(keeps_count());
    }

    /**
     * @brief Gives the rest after some elements.
     *
     * @param[in] _count  how many elements to leave out; back, where it is less
     *                    than 0.
     * @return a subrange of the rest.
     */
    template<typename Given = Iter,
             typename enable_if<
                 re_std::internal::is_forward_iterator<Given>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    subrange
    next(
        iter_difference_t<Iter> _count = 1
    ) const&
    {
        subrange rest(*this);

        rest.advance(_count);

        return rest;
    }

    /**
     * @brief The same, of one that is not needed again.
     *
     * @param[in] _count  how many elements to leave out.
     * @return a subrange of the rest.
     */
    RE_STD_CONSTEXPR_CPP14
    subrange
    next(
        iter_difference_t<Iter> _count = 1
    ) &&
    {
        advance(_count);

        return re_std::move(*this);
    }

    /**
     * @brief Gives one that begins some elements earlier.
     *
     * @param[in] _count  how many elements earlier.
     * @return that one.
     */
    template<typename Given = Iter,
             typename enable_if<
                 re_std::internal::is_bidirectional_iterator<Given>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    subrange
    prev(
        iter_difference_t<Iter> _count = 1
    ) const
    {
        subrange more(*this);

        more.advance(-_count);

        return more;
    }

    /**
     * @brief Leaves elements out at the begin, no more than there are; or takes
     *        some in, where it is less than 0.
     *
     * @param[in] _count  how many.
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    subrange&
    advance(
        iter_difference_t<Iter> _count
    )
    {
        advance_by(_count,
                   re_std::internal::is_bidirectional_iterator<Iter>());

        return *this;
    }

private:
    /**
     * @brief Makes one of a range whose iterators tell the size, or that is not
     *        to have one.
     *
     * @param[in] _range  the range.
     */
    template<typename Range>
    RE_STD_CONSTEXPR
    subrange(
        Range& _range,
        false_type
    )
        : m_begin(ranges::begin(_range)),
          m_end(ranges::end(_range))
    {}

    /**
     * @brief Makes one of a range that tells its size.
     *
     * @param[in] _range  the range.
     */
    template<typename Range>
    RE_STD_CONSTEXPR
    subrange(
        Range& _range,
        true_type
    )
        : counter(static_cast<count>(ranges::size(_range))),
          m_begin(ranges::begin(_range)),
          m_end(ranges::end(_range))
    {}

    /**
     * @brief Gives the size that is kept.
     *
     * @return the size.
     */
    template<typename = void>
    RE_STD_CONSTEXPR
    count
    size_by(
        true_type
    ) const
    {
        return this->m_count;
    }

    /**
     * @brief Gives the size that the iterators tell.
     *
     * @return the size.
     */
    template<typename = void>
    RE_STD_CONSTEXPR
    count
    size_by(
        false_type
    ) const
    {
        return static_cast<count>(m_end - m_begin);
    }

    /**
     * @brief Goes back, where it is less than 0, or on.
     *
     * @param[in] _count  how many.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    void
    advance_by(
        iter_difference_t<Iter> _count,
        true_type
    )
    {
        if (_count < 0)
        {
            ranges::advance(m_begin, _count);
            grow(static_cast<count>(-_count), keeps_count());

            return;
        }

        advance_by(_count, false_type());

        return;
    }

    /**
     * @brief Goes on.
     *
     * @param[in] _count  how many.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    void
    advance_by(
        iter_difference_t<Iter> _count,
        false_type
    )
    {
        const iter_difference_t<Iter> left =
            ranges::advance(m_begin, _count, m_end);

        shrink(static_cast<count>(_count - left), keeps_count());

        return;
    }

    /**
     * @brief Counts more.
     *
     * @param[in] _more  how many.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    void
    grow(
        count _more,
        true_type
    )
    {
        this->m_count += _more;

        return;
    }

    /**
     * @brief Counts nothing.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    void
    grow(
        count,
        false_type
    )
    {
        return;
    }

    /**
     * @brief Counts fewer.
     *
     * @param[in] _fewer  how many.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    void
    shrink(
        count _fewer,
        true_type
    )
    {
        this->m_count -= _fewer;

        return;
    }

    /**
     * @brief Counts nothing.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    void
    shrink(
        count,
        false_type
    )
    {
        return;
    }

    Iter m_begin = Iter();
    RE_STD_NO_UNIQUE_ADDRESS Sent m_end = Sent();
};


//==============================================================================
// 3.  DEDUCTION GUIDES
//==============================================================================

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Iter,
         typename Sent,
         typename enable_if<
             re_std::internal::is_sentinel_for<Sent, Iter>::value,
             int>::type = 0>
subrange(
    Iter,
    Sent
) -> subrange<Iter, Sent>;

template<typename Iter,
         typename Sent,
         typename enable_if<
             re_std::internal::is_sentinel_for<Sent, Iter>::value,
             int>::type = 0>
subrange(
    Iter,
    Sent,
    typename make_unsigned<iter_difference_t<Iter> >::type
) -> subrange<Iter, Sent, subrange_kind::sized>;

template<typename Range,
         typename enable_if<
             re_std::internal::is_borrowed_range<Range>::value,
             int>::type = 0>
subrange(
    Range&&
) -> subrange<
         iterator_t<Range>,
         sentinel_t<Range>,
         ( ( (re_std::internal::is_sized_range<Range>::value) ||
             (re_std::internal::is_sized_sentinel_for<
                  sentinel_t<Range>,
                  iterator_t<Range> >::value) )
           ? subrange_kind::sized
           : subrange_kind::unsized )>;

template<typename Range,
         typename enable_if<
             re_std::internal::is_borrowed_range<Range>::value,
             int>::type = 0>
subrange(
    Range&&,
    typename make_unsigned<range_difference_t<Range> >::type
) -> subrange<iterator_t<Range>, sentinel_t<Range>, subrange_kind::sized>;

#endif


//==============================================================================
// 4.  ITS PARTS
//==============================================================================

/**
 * @brief Gives the iterator of a subrange.
 *
 * @param[in] _subrange  the subrange.
 * @return the iterator.
 */
template<std::size_t Index,
         typename    Iter,
         typename    Sent,
         subrange_kind Kind,
         typename enable_if<
             ( (Index == 0) &&
               (re_std::internal::is_copyable<Iter>::value) ),
             int>::type = 0>
RE_STD_CONSTEXPR
Iter
get(
    const subrange<Iter, Sent, Kind>& _subrange
)
{
    return _subrange.begin();
}

/**
 * @brief Gives the end of a subrange.
 *
 * @param[in] _subrange  the subrange.
 * @return the end.
 */
template<std::size_t Index,
         typename    Iter,
         typename    Sent,
         subrange_kind Kind,
         typename enable_if<(Index == 1),
                            int>::type = 0>
RE_STD_CONSTEXPR
Sent
get(
    const subrange<Iter, Sent, Kind>& _subrange
)
{
    return _subrange.end();
}

/**
 * @brief Gives the iterator of a subrange that is not needed again.
 *
 * @param[in] _subrange  the subrange.
 * @return the iterator.
 */
template<std::size_t Index,
         typename    Iter,
         typename    Sent,
         subrange_kind Kind,
         typename enable_if<(Index == 0),
                            int>::type = 0>
RE_STD_CONSTEXPR_CPP14
Iter
get(
    subrange<Iter, Sent, Kind>&& _subrange
)
{
    return re_std::move(_subrange).begin();
}

/**
 * @brief Gives the end of a subrange that is not needed again.
 *
 * @param[in] _subrange  the subrange.
 * @return the end.
 */
template<std::size_t Index,
         typename    Iter,
         typename    Sent,
         subrange_kind Kind,
         typename enable_if<(Index == 1),
                            int>::type = 0>
RE_STD_CONSTEXPR_CPP14
Sent
get(
    subrange<Iter, Sent, Kind>&& _subrange
)
{
    return _subrange.end();
}

}  // ranges

using ranges::get;
using ranges::subrange;

// enable_borrowed_range<subrange<Iter, Sent, Kind>>
//   trait: true: its iterators are the range's that it was made of.
template<typename              Iter,
         typename              Sent,
         ranges::subrange_kind Kind>
struct enable_borrowed_range<ranges::subrange<Iter, Sent, Kind> >
    : true_type
{};

// tuple_size<subrange<Iter, Sent, Kind>>
//   trait: 2.
template<typename              Iter,
         typename              Sent,
         ranges::subrange_kind Kind>
struct tuple_size<ranges::subrange<Iter, Sent, Kind> >
    : integral_constant<std::size_t, 2>
{};

// tuple_element<Index, subrange<Iter, Sent, Kind>>
//   trait: the type of the iterator, and of the end.
template<typename              Iter,
         typename              Sent,
         ranges::subrange_kind Kind>
struct tuple_element<0, ranges::subrange<Iter, Sent, Kind> >
{
    // type
    //   type: Iter.
    typedef Iter type;
};

template<typename              Iter,
         typename              Sent,
         ranges::subrange_kind Kind>
struct tuple_element<1, ranges::subrange<Iter, Sent, Kind> >
{
    // type
    //   type: Sent.
    typedef Sent type;
};

template<typename              Iter,
         typename              Sent,
         ranges::subrange_kind Kind>
struct tuple_element<0, const ranges::subrange<Iter, Sent, Kind> >
{
    // type
    //   type: Iter: what get gives is a copy.
    typedef Iter type;
};

template<typename              Iter,
         typename              Sent,
         ranges::subrange_kind Kind>
struct tuple_element<1, const ranges::subrange<Iter, Sent, Kind> >
{
    // type
    //   type: Sent.
    typedef Sent type;
};

}  // re_std

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

// what the language's structured bindings ask is std's
namespace std
{

template<typename                      Iter,
         typename                      Sent,
         re_std::ranges::subrange_kind Kind>
struct tuple_size<re_std::ranges::subrange<Iter, Sent, Kind> >
    : integral_constant<size_t, 2>
{};

template<size_t                        Index,
         typename                      Iter,
         typename                      Sent,
         re_std::ranges::subrange_kind Kind>
struct tuple_element<Index, re_std::ranges::subrange<Iter, Sent, Kind> >
    : re_std::tuple_element<Index, re_std::ranges::subrange<Iter, Sent, Kind> >
{};

template<size_t                        Index,
         typename                      Iter,
         typename                      Sent,
         re_std::ranges::subrange_kind Kind>
struct tuple_element<Index, const re_std::ranges::subrange<Iter, Sent, Kind> >
    : re_std::tuple_element<Index, re_std::ranges::subrange<Iter, Sent, Kind> >
{};

}  // std

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_SUBRANGE_HPP
