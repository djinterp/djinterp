/*******************************************************************************
* djinterp [re_std]                                               split_view.hpp
*
* split_view, and views::split:
*   The parts of a range that a pattern, or one element, is between, each a
* subrange of it: the words of a line. The range is gone through more than once;
* for what is read once there is lazy_split_view.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::split_view and re_std::views::split,
* part of re_std's <ranges>; it needs C++11 or later:
*
*     for (auto word : line | re_std::views::split(' ')) { ... }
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
* path:      /inc/re_std/cpp/ranges/split_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_SPLIT_VIEW_HPP
#define RE_STD_RANGES_SPLIT_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../functional/ranges_comparisons.hpp"  // ranges::equal_to
#include "../iterator/algorithm_requirements.hpp"  // is_indirectly_comparable
#include "../iterator/iterator_checks.hpp"    // is_sentinel_for and its kin
#include "../iterator/range_operations.hpp"   // ranges::advance, next
#include "../iterator/std_iterator_tags.hpp"  // the tags that std knows
#include "../memory/addressof.hpp"            // addressof
#include "../optional/in_place.hpp"           // in_place, in_place_t
#include "../type_traits/type_traits.hpp"     // conditional, enable_if, is_...
#include "../utility/declval.hpp"             // declval
#include "../utility/forward.hpp"             // forward
#include "../utility/move.hpp"                // move
#include "./all.hpp"                          // views::all
#include "./iterator_t.hpp"                   // iterator_t
#include "./non_propagating_cache.hpp"        // non_propagating_cache
#include "./range_adaptor_closure.hpp"        // range_adaptor_closure
#include "./range_checks.hpp"                 // is_range and its kin
#include "./range_difference_t.hpp"           // range_difference_t
#include "./range_value_t.hpp"                // range_value_t
#include "./ranges_access.hpp"                // ranges::begin, end, size
#include "./sentinel_t.hpp"                   // sentinel_t
#include "./single_view.hpp"                  // single_view
#include "./subrange.hpp"                     // subrange
#include "./view_interface.hpp"               // view_interface


namespace re_std
{

namespace internal
{

    // is_split_by
    //   trait: whether a Pattern is looked for among the elements of a Range
    // that is gone through more than once.
    template<typename Range,
             typename Pattern,
             bool     AreForward = ( (is_forward_range<Range>::value) &&
                                     (is_forward_range<Pattern>::value) )>
    struct is_split_by
        : false_type
    {};

    // is_split_by<Range, Pattern, true>
    //   trait: asks whether the elements of the two are compared.
    template<typename Range,
             typename Pattern>
    struct is_split_by<Range, Pattern, true>
        : is_indirectly_comparable<ranges::iterator_t<Range>,
                                   ranges::iterator_t<Pattern>,
                                   ranges::equal_to>
    {};

    /**
     * @brief Finds the first place where the elements of a range are those of a
     *        pattern.
     *
     * @param[in] _first        where to begin.
     * @param[in] _last         the end of the range.
     * @param[in] _pattern      the begin of the pattern.
     * @param[in] _pattern_end  the end of it.
     * @return the elements that are; the end, twice, where there is no such
     *         place.
     */
    template<typename Iter,
             typename Sent,
             typename PatternIter,
             typename PatternSent>
    RE_STD_CONSTEXPR_CPP14
    ranges::subrange<Iter>
    find_pattern(
        Iter        _first,
        Sent        _last,
        PatternIter _pattern,
        PatternSent _pattern_end
    )
    {
        for (;; ++_first)
        {
            Iter        at    = _first;
            PatternIter other = _pattern;

            while (true)
            {
                if (other == _pattern_end)
                {
                    return ranges::subrange<Iter>(_first, at);
                }

                if (at == _last)
                {
                    // no place is left: the end, twice
                    return ranges::subrange<Iter>(at, at);
                }

                if (!static_cast<bool>(*at == *other))
                {
                    break;
                }

                ++at;
                ++other;
            }
        }
    }

}  // internal

namespace ranges
{

// split_view
//   class: the parts of a View that a Pattern is between, each a subrange: the
// words of a line.
template<typename View,
         typename Pattern>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value)     &&
              (re_std::internal::is_view<Pattern>::value)  &&
              (re_std::internal::is_split_by<View, Pattern>::value))
#endif
class split_view
    : public view_interface<split_view<View, Pattern> >
{
    static_assert(re_std::internal::is_view<View>::value,
        "re_std::ranges: a view is made of a view; views::all makes one of a "
        "range");

    static_assert(re_std::internal::is_split_by<View, Pattern>::value,
        "re_std::ranges::split_view: the view is gone through more than once, "
        "and its elements are compared with the pattern's");

    class iterator;
    class sentinel;

public:
    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = View,
             typename Other = Pattern,
             typename enable_if<
                 ( (is_default_constructible<Held>::value) &&
                   (is_default_constructible<Other>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    split_view() noexcept(
        ( (is_nothrow_default_constructible<Held>::value) &&
          (is_nothrow_default_constructible<Other>::value) ))
        : m_base(),
          m_pattern(),
          m_begin()
    {}

    /**
     * @brief Makes one of a view and of what is between its parts.
     *
     * @param[in] _base     the view.
     * @param[in] _pattern  what is between two parts.
     */
    RE_STD_CONSTEXPR explicit
    split_view(
        View    _base,
        Pattern _pattern
    )
        : m_base(re_std::move(_base)),
          m_pattern(re_std::move(_pattern)),
          m_begin()
    {}

    /**
     * @brief Makes one of a range, and the one element that is between its
     *        parts.
     *
     * @param[in] _range    the range, forwarded.
     * @param[in] _between  the element.
     */
    template<typename Range,
             typename enable_if<
                 ( (re_std::internal::is_input_range<Range>::value)       &&
                   (is_constructible<View, views::all_t<Range> >::value)  &&
                   (is_constructible<
                        Pattern,
                        single_view<range_value_t<Range> > >::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    split_view(
        Range&&              _range,
        range_value_t<Range> _between
    )
        : m_base(views::all(re_std::forward<Range>(_range))),
          m_pattern(single_view<range_value_t<Range> >(
              re_std::move(_between))),
          m_begin()
    {}

    /**
     * @brief Gives the view that it is made of.
     *
     * @return a copy of it.
     */
    template<typename Kept = View,
             typename enable_if<is_copy_constructible<Kept>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    Kept
    base() const&
    {
        return m_base;
    }

    /**
     * @brief Gives the view that it is made of, moved.
     *
     * @return the view.
     */
    RE_STD_CONSTEXPR_CPP14
    View
    base() &&
    {
        return re_std::move(m_base);
    }

    /**
     * @brief Gives an iterator to the first part; where that ends is looked for
     *        once.
     *
     * @return the iterator.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator
    begin()
    {
        if (!m_begin.has_value())
        {
            m_begin.emplace(find_next(ranges::begin(m_base)));
        }

        return iterator(*this, ranges::begin(m_base), *m_begin);
    }

    /**
     * @brief Gives the end, as an iterator, where the view has one.
     *
     * @return an iterator.
     */
    template<typename Base = View,
             typename enable_if<
                 re_std::internal::is_common_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator
    end()
    {
        return iterator(*this,
                        ranges::end(m_base),
                        subrange<iterator_t<View> >());
    }

    /**
     * @brief Gives the end, where the view has no iterator for it.
     *
     * @return a sentinel.
     */
    template<typename Base = View,
             typename enable_if<
                 !re_std::internal::is_common_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    sentinel
    end()
    {
        return sentinel(*this);
    }

private:
    /**
     * @brief Finds where the pattern is next: an empty one after one element.
     *
     * @param[in] _from  where to begin.
     * @return the elements that are the pattern; the end, twice, where there
     *         are none.
     */
    RE_STD_CONSTEXPR_CPP14
    subrange<iterator_t<View> >
    find_next(
        iterator_t<View> _from
    )
    {
        typedef subrange<iterator_t<View> > part;

        part found = re_std::internal::find_pattern(re_std::move(_from),
                                                    ranges::end(m_base),
                                                    ranges::begin(m_pattern),
                                                    ranges::end(m_pattern));

        if ( (found.begin() != ranges::end(m_base)) &&
             (ranges::empty(m_pattern)) )
        {
            return part(ranges::next(found.begin()),
                        ranges::next(found.end()));
        }

        return found;
    }

    // begin_cache
    //   type: room for where the first pattern is.
    typedef re_std::internal::non_propagating_cache<
        subrange<iterator_t<View> > > begin_cache;

    View        m_base;
    Pattern     m_pattern;
    begin_cache m_begin;
};

// split_view::iterator
//   class: an iterator over the parts.
template<typename View,
         typename Pattern>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value)     &&
              (re_std::internal::is_view<Pattern>::value)  &&
              (re_std::internal::is_split_by<View, Pattern>::value))
#endif
class split_view<View, Pattern>::iterator
{
    friend split_view;

    friend class sentinel;

public:
    // iterator_concept, iterator_category
    //   type: how it goes; and an input iterator to C++17, for it gives a part
    // that it makes.
    typedef re_std::internal::std_forward_tag iterator_concept;
    typedef re_std::internal::std_input_tag   iterator_category;

    // value_type, difference_type, reference, pointer
    //   type: a part, and the distance's between two elements.
    typedef subrange<iterator_t<View> > value_type;
    typedef range_difference_t<View>    difference_type;
    typedef subrange<iterator_t<View> > reference;
    typedef void                        pointer;

    /**
     * @brief Makes one of nothing.
     */
    RE_STD_CONSTEXPR
    iterator() noexcept(
        is_nothrow_default_constructible<
            iterator_t<View> >::value)
        : m_parent(nullptr),
          m_current(),
          m_next(),
          m_ends_empty(false)
    {}

    /**
     * @brief Gives where the part begins.
     *
     * @return an iterator of the view.
     */
    RE_STD_CONSTEXPR
    iterator_t<View>
    base() const
    {
        return m_current;
    }

    /**
     * @brief Gives the part.
     *
     * @return the elements before the next pattern.
     */
    RE_STD_CONSTEXPR
    value_type
    operator*() const
    {
        return value_type(m_current, m_next.begin());
    }

    /**
     * @brief Goes to the next element.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator++()
    {
        m_current = m_next.begin();

        if (m_current != ranges::end(m_parent->m_base))
        {
            m_current = m_next.end();

            if (m_current == ranges::end(m_parent->m_base))
            {
                // the pattern was the last: a part of nothing is after it
                m_ends_empty = true;
                m_next       = value_type(m_current, m_current);
            }
            else
            {
                m_next = m_parent->find_next(m_current);
            }
        }
        else
        {
            m_ends_empty = false;
        }

        return *this;
    }

    /**
     * @brief Goes to the next element.
     *
     * @return one that is where this one was.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator
    operator++(
        int
    )
    {
        iterator old(*this);

        ++*this;

        return old;
    }

    /**
     * @brief Says whether two iterators are at the same element.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if they are.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const iterator& _a,
        const iterator& _b
    )
    {
        return ( (static_cast<bool>(_a.m_current == _b.m_current)) &&
                 (_a.m_ends_empty == _b.m_ends_empty) );
    }

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says whether two iterators are not.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return the opposite.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator!=(
        const iterator& _a,
        const iterator& _b
    )
    {
        return !(_a == _b);
    }

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

private:
    /**
     * @brief Makes one of a view, where a part begins, and where the pattern is
     *        next.
     *
     * @param[in,out] _parent   the view.
     * @param[in]     _current  where the part begins.
     * @param[in]     _next     the pattern.
     */
    RE_STD_CONSTEXPR
    iterator(
        split_view&      _parent,
        iterator_t<View> _current,
        value_type       _next
    )
        : m_parent(re_std::addressof(_parent)),
          m_current(re_std::move(_current)),
          m_next(re_std::move(_next)),
          m_ends_empty(false)
    {}

    split_view*      m_parent;
    iterator_t<View> m_current;
    value_type       m_next;
    bool             m_ends_empty;
};

// split_view::sentinel
//   class: the end, where that is no iterator.
template<typename View,
         typename Pattern>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value)     &&
              (re_std::internal::is_view<Pattern>::value)  &&
              (re_std::internal::is_split_by<View, Pattern>::value))
#endif
class split_view<View, Pattern>::sentinel
{
    friend split_view;

public:
    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = sentinel_t<View>,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    sentinel() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_end()
    {}

    /**
     * @brief Says whether an iterator is at the end.
     *
     * @param[in] _a  the iterator.
     * @param[in] _b  the end.
     * @return true if it is.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const iterator& _a,
        const sentinel& _b
    )
    {
        return _b.is_at(_a);
    }

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says whether an iterator is at the end.
     *
     * @param[in] _a  the end.
     * @param[in] _b  the iterator.
     * @return true if it is.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const sentinel& _a,
        const iterator& _b
    )
    {
        return (_b == _a);
    }

    /**
     * @brief Says whether an iterator is not at the end.
     *
     * @param[in] _a  the iterator.
     * @param[in] _b  the end.
     * @return the opposite.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator!=(
        const iterator& _a,
        const sentinel& _b
    )
    {
        return !(_a == _b);
    }

    /**
     * @brief Says whether an iterator is not at the end.
     *
     * @param[in] _a  the end.
     * @param[in] _b  the iterator.
     * @return the opposite.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator!=(
        const sentinel& _a,
        const iterator& _b
    )
    {
        return !(_b == _a);
    }

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

private:
    /**
     * @brief Makes one of a view's end.
     *
     * @param[in,out] _parent  the view.
     */
    RE_STD_CONSTEXPR explicit
    sentinel(
        split_view& _parent
    )
        : m_end(ranges::end(_parent.m_base))
    {}

    /**
     * @brief Says whether an iterator is past the last part.
     *
     * @param[in] _at  the iterator.
     * @return true if it is.
     */
    RE_STD_CONSTEXPR
    bool
    is_at(
        const iterator& _at
    ) const
    {
        return ( (static_cast<bool>(_at.m_current == m_end)) &&
                 (!_at.m_ends_empty) );
    }

    sentinel_t<View> m_end;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Range,
         typename Pattern>
split_view(
    Range&&,
    Pattern&&
) -> split_view<views::all_t<Range>, views::all_t<Pattern> >;

template<typename Range>
split_view(
    Range&&,
    range_value_t<Range>
) -> split_view<views::all_t<Range>,
                single_view<range_value_t<Range> > >;

#endif

}  // ranges

using ranges::split_view;

namespace internal
{

    // split_made
    //   trait: what views::split makes of a Range and what is Given with it:
    // nothing here.
    template<typename Range,
             typename Given,
             int      Way>
    struct split_made
    {};

    // split_made<Range, Given, 1>
    //   trait: a view of the range and of the pattern.
    template<typename Range,
             typename Given>
    struct split_made<Range, Given, 1>
        : type_identity<ranges::split_view<ranges::views::all_t<Range>,
                                               ranges::views::all_t<Given> > >
    {};

    // split_made<Range, Given, 2>
    //   trait: a view of the range, and of the one element that is given.
    template<typename Range,
             typename Given>
    struct split_made<Range, Given, 2>
        : type_identity<ranges::split_view<
              ranges::views::all_t<Range>,
              ranges::single_view<ranges::range_value_t<Range> > > >
    {};

    // is_split_pattern
    //   trait: whether what is Given is itself a pattern for a Range.
    template<typename Range,
             typename Given,
             bool     IsRange = ( (is_viewable_range<Range>::value) &&
                                  (is_viewable_range<Given>::value) )>
    struct is_split_pattern
        : false_type
    {};

    // is_split_pattern<Range, Given, true>
    //   trait: asks.
    template<typename Range,
             typename Given>
    struct is_split_pattern<Range, Given, true>
        : is_split_by<ranges::views::all_t<Range>,
                         ranges::views::all_t<Given> >
    {};

    // is_split_element
    //   trait: whether what is Given becomes an element of a Range.
    template<typename Range,
             typename Given,
             bool     IsRange = ( (is_viewable_range<Range>::value) &&
                                  (is_forward_range<Range>::value) )>
    struct is_split_element
        : false_type
    {};

    // is_split_element<Range, Given, true>
    //   trait: asks.
    template<typename Range,
             typename Given>
    struct is_split_element<Range, Given, true>
        : is_convertible<Given,
                         ranges::range_value_t<Range> >
    {};

    // split_way
    //   trait: which of the two views it is: 1 of a pattern, 2 of an element, 0
    // none.
    template<typename Range,
             typename Given>
    struct split_way
        : integral_constant<
              int,
              ( is_split_pattern<Range, Given>::value
                ? 1
                : ( is_split_element<Range, Given>::value ? 2 : 0 ) )>
    {};

    // split_fn
    //   struct: views::split.
    struct split_fn
    {
        /**
         * @brief Makes a view of the parts of a range that a pattern, or an
         *        element, is between.
         *
         * @param[in] _range    the range, forwarded.
         * @param[in] _between  what is between two parts: a range of elements,
         *                      or one, forwarded.
         * @return the view.
         */
        template<typename Range,
                 typename Given>
        RE_STD_CONSTEXPR
        typename split_made<Range,
                                Given,
                                split_way<Range, Given>::value>::type
        operator()(
            Range&& _range,
            Given&& _between
        ) const
        {
            return of(re_std::forward<Range>(_range),
                      re_std::forward<Given>(_between),
                      integral_constant<int, split_way<Range, Given>::value>());
        }

        /**
         * @brief Keeps what is between two parts, for a range that comes after
         *        a |.
         *
         * @param[in] _between  a range, or an element, forwarded.
         * @return the closure.
         */
        template<typename Given,
                 typename enable_if<
                     is_constructible<typename decay<Given>::type,
                                      Given>::value,
                     int>::type = 0>
        RE_STD_CONSTEXPR
        adaptor_bound_to<split_fn, Given>
        operator()(
            Given&& _between
        ) const
        {
            return adaptor_bound_to<split_fn, Given>(
                in_place,
                re_std::forward<Given>(_between));
        }

    private:
        /**
         * @brief Makes it of a pattern.
         *
         * @param[in] _range    the range, forwarded.
         * @param[in] _between  the pattern, forwarded.
         * @return the view.
         */
        template<typename Range,
                 typename Given>
        static RE_STD_CONSTEXPR
        typename split_made<Range, Given, 1>::type
        of(
            Range&& _range,
            Given&& _between,
            integral_constant<int, 1>
        )
        {
            return typename split_made<Range, Given, 1>::type(
                ranges::views::all(re_std::forward<Range>(_range)),
                ranges::views::all(re_std::forward<Given>(_between)));
        }

        /**
         * @brief Makes it of an element.
         *
         * @param[in] _range    the range, forwarded.
         * @param[in] _between  the element, forwarded.
         * @return the view.
         */
        template<typename Range,
                 typename Given>
        static RE_STD_CONSTEXPR
        typename split_made<Range, Given, 2>::type
        of(
            Range&& _range,
            Given&& _between,
            integral_constant<int, 2>
        )
        {
            return typename split_made<Range, Given, 2>::type(
                re_std::forward<Range>(_range),
                re_std::forward<Given>(_between));
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // split
    //   object: makes a view of the parts of a range that a pattern is between.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::split_fn split{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_SPLIT_VIEW_HPP
