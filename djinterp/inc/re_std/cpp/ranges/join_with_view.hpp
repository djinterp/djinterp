/*******************************************************************************
* djinterp [re_std]                                           join_with_view.hpp
*
* join_with_view, and views::join_with:
*   The elements of the ranges that a range gives, as one, with one element or
* those of a pattern between two: words with a blank between them (C++23).
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::join_with_view and
* re_std::views::join_with, part of re_std's <ranges>; it needs C++11 or later:
*
*     re_std::string line = words | re_std::views::join_with(' ')
*                                 | re_std::ranges::to<re_std::string>();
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
* path:      /inc/re_std/cpp/ranges/join_with_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.25
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_JOIN_WITH_VIEW_HPP
#define RE_STD_RANGES_JOIN_WITH_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../concepts/concept_traits.hpp"     // compares_equal, is_copyable
#include "../iterator/algorithm_requirements.hpp"  // is_indirectly_swappable
#include "../iterator/iter_move.hpp"          // ranges::iter_move
#include "../iterator/iter_swap.hpp"          // ranges::iter_swap
#include "../iterator/iterator_checks.hpp"    // is_sentinel_for and its kin
#include "../iterator/std_iterator_tags.hpp"  // the tags that std knows
#include "../memory/addressof.hpp"            // addressof
#include "../optional/in_place.hpp"           // in_place, in_place_t
#include "../type_traits/type_traits.hpp"     // conditional, enable_if, is_...
#include "../utility/declval.hpp"             // declval
#include "../utility/forward.hpp"             // forward
#include "../utility/in_place_index.hpp"      // in_place_index_t
#include "../utility/move.hpp"                // move
#include "../variant/variant.hpp"             // variant
#include "../variant/variant_compare.hpp"     // == of two
#include "../variant/variant_get.hpp"         // get
#include "./all.hpp"                          // views::all
#include "./concatable.hpp"                   // is_concatable, concat_types
#include "./iterator_t.hpp"                   // iterator_t
#include "./join_view.hpp"                    // joins_as, way_tag
#include "./non_propagating_cache.hpp"        // non_propagating_cache
#include "./range_adaptor_closure.hpp"        // range_adaptor_closure
#include "./range_checks.hpp"                 // is_range and its kin
#include "./range_difference_t.hpp"           // range_difference_t
#include "./range_reference_t.hpp"            // range_reference_t
#include "./range_value_t.hpp"                // range_value_t
#include "./ranges_access.hpp"                // ranges::begin, end, size
#include "./sentinel_t.hpp"                   // sentinel_t
#include "./single_view.hpp"                  // single_view
#include "./view_interface.hpp"               // view_interface
#include "./view_iterator_tags.hpp"           // the tags of a view's iterators


namespace re_std
{

namespace internal
{

    // is_joined_with
    //   trait: whether the elements of the ranges in a Range, and those of a
    // Pattern between them, are given as one.
    template<typename Range,
             typename Pattern,
             bool     IsRead = ( (is_input_range<Range>::value) &&
                                 (is_forward_range<Pattern>::value) )>
    struct is_joined_with
        : false_type
    {};

    // is_joined_with<Range, Pattern, true>
    //   trait: asks.
    template<typename Range,
             typename Pattern>
    struct is_joined_with<Range, Pattern, true>
        : conjunction<
              is_input_range<ranges::range_reference_t<Range> >,
              is_concatable<ranges::range_reference_t<Range>, Pattern> >
    {};

    // is_const_joined_with
    //   trait: whether a const view of ranges is one whose elements are gone
    // through more than once, and there, with a Pattern between.
    template<typename Base,
             typename Pattern,
             bool     IsJoined = ( (is_const_joined<Base>::value) &&
                                   (is_forward_range<Pattern>::value) )>
    struct is_const_joined_with
        : false_type
    {};

    // is_const_joined_with<Base, Pattern, true>
    //   trait: asks whether the two are given as one.
    template<typename Base,
             typename Pattern>
    struct is_const_joined_with<Base, Pattern, true>
        : is_concatable<ranges::range_reference_t<Base>, Pattern>
    {};

    // joins_with_as
    //   trait: how an iterator over them goes, as a number: 2 backwards as
    // well, 1 more than once, 0 once.
    template<typename Base,
             typename Pattern>
    struct joins_with_as
        : integral_constant<
              int,
              ( ( (joins_as<Base>::value == 2) &&
                  ( (!is_bidirectional_range<Pattern>::value) ||
                    (!is_common_range<Pattern>::value) ) )
                ? 1
                : joins_as<Base>::value )>
    {};

    // join_with_category
    //   trait: the category of such an iterator: by those of the three that it
    // goes by, where what it gives is there.
    template<typename Base,
             typename Pattern>
    struct join_with_category
    {
    private:
        // the number of each, and that of all
        static constexpr int outer = way_of_category<
            typename category_of<ranges::iterator_t<Base> >::type>::value;
        static constexpr int inner = way_of_category<
            typename category_of<ranges::iterator_t<
                ranges::range_reference_t<Base> > >::type>::value;
        static constexpr int between = way_of_category<
            typename category_of<
                ranges::iterator_t<Pattern> >::type>::value;
        static constexpr int least =
            ( ( (outer <= inner) && (outer <= between) )
              ? outer
              : ( (inner <= between) ? inner : between ) );

        // both have an iterator for the end
        static constexpr bool is_common =
            ( (is_common_range<ranges::range_reference_t<Base> >::value) &&
              (is_common_range<Pattern>::value) );

        // what it gives is a reference
        static constexpr bool is_there = is_reference<
            typename concat_types<
                void,
                ranges::range_reference_t<Base>,
                Pattern>::reference>::value;

    public:
        // type
        //   type: the tag.
        typedef typename way_tag<
            ( !is_there
              ? 0
              : ( ( (least == 2) && (!is_common) ) ? 1 : least ) )>::type type;
    };

}  // internal

namespace ranges
{

// join_with_view
//   class: the elements of the ranges that a View gives, with those of a
// Pattern between two.
template<typename View,
         typename Pattern>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value)     &&
              (re_std::internal::is_view<Pattern>::value)  &&
              (re_std::internal::is_joined_with<View, Pattern>::value))
#endif
class join_with_view
    : public view_interface<join_with_view<View, Pattern> >
{
    static_assert(re_std::internal::is_view<View>::value,
        "re_std::ranges: a view is made of a view; views::all makes one of a "
        "range");

    static_assert(re_std::internal::is_joined_with<View, Pattern>::value,
        "re_std::ranges::join_with_view: the elements of the view are ranges, "
        "and theirs and the pattern's can be given as one type");

    template<bool IsConst>
    class iterator;

    template<bool IsConst>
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
    join_with_view() noexcept(
        ( (is_nothrow_default_constructible<Held>::value) &&
          (is_nothrow_default_constructible<Other>::value) ))
        : m_base(),
          m_outer(),
          m_inner(),
          m_pattern()
    {}

    /**
     * @brief Makes one of a view of ranges, and what is given between two.
     *
     * @param[in] _base     the view.
     * @param[in] _pattern  what is given between two.
     */
    RE_STD_CONSTEXPR explicit
    join_with_view(
        View    _base,
        Pattern _pattern
    )
        : m_base(re_std::move(_base)),
          m_outer(),
          m_inner(),
          m_pattern(re_std::move(_pattern))
    {}

    /**
     * @brief Makes one of a range of ranges, and the one element that is given
     *        between two.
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
                        single_view<range_value_t<
                            range_reference_t<View> > > >::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR explicit
    join_with_view(
        Range&&                                 _range,
        range_value_t<range_reference_t<View> > _between
    )
        : m_base(views::all(re_std::forward<Range>(_range))),
          m_outer(),
          m_inner(),
          m_pattern(single_view<range_value_t<range_reference_t<View> > >(
              re_std::move(_between)))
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
     * @brief Gives an iterator to the first element of the ranges.
     *
     * @return the iterator.
     */
    template<typename Base = View,
             typename enable_if<
                 re_std::internal::is_forward_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator<( (re_std::internal::is_simple_view<Base>::value)     &&
               (re_std::internal::is_simple_view<Pattern>::value)  &&
               (is_reference<range_reference_t<Base> >::value) )>
    begin()
    {
        return iterator<( (re_std::internal::is_simple_view<Base>::value)     &&
                          (re_std::internal::is_simple_view<Pattern>::value)  &&
                          (is_reference<range_reference_t<Base> >::value) )>(
            *this, ranges::begin(m_base));
    }

    /**
     * @brief Gives an iterator to the first element of ranges that are gone
     *        through once; the view has the iterator over them.
     *
     * @return the iterator.
     */
    template<typename Base = View,
             typename enable_if<
                 !re_std::internal::is_forward_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator<is_const<Base>::value>
    begin()
    {
        m_outer.emplace(ranges::begin(m_base));

        return iterator<false>(*this);
    }

    /**
     * @brief Gives an iterator to the first element of the ranges of a const
     *        one.
     *
     * @return the iterator.
     */
    template<typename Base = const View,
             typename enable_if<
                 re_std::internal::is_const_joined_with<
                     Base,
                     const Pattern>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator<is_const<Base>::value>
    begin() const
    {
        return iterator<true>(*this, ranges::begin(m_base));
    }

    /**
     * @brief Gives the end, as an iterator, where the view and the ranges have
     *        one.
     *
     * @return an iterator.
     */
    template<typename Base = View,
             typename enable_if<
                 re_std::internal::is_joined_common<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator<( (re_std::internal::is_simple_view<Base>::value) &&
       (re_std::internal::is_simple_view<Pattern>::value) )>
    end()
    {
        return iterator<( (re_std::internal::is_simple_view<Base>::value) &&
           (re_std::internal::is_simple_view<Pattern>::value) )>(
               *this,
               ranges::end(m_base));
    }

    /**
     * @brief Gives the end, where one has none.
     *
     * @return a sentinel.
     */
    template<typename Base = View,
             typename enable_if<
                 !re_std::internal::is_joined_common<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    sentinel<( (re_std::internal::is_simple_view<Base>::value) &&
       (re_std::internal::is_simple_view<Pattern>::value) )>
    end()
    {
        return sentinel<( (re_std::internal::is_simple_view<Base>::value) &&
           (re_std::internal::is_simple_view<Pattern>::value) )>(*this);
    }

    /**
     * @brief Gives the end of a const one, as an iterator, where the view and
     *        the ranges have one.
     *
     * @return an iterator.
     */
    template<typename Base = const View,
             typename enable_if<
                 ( (re_std::internal::is_const_joined_with<
                     Base,
                     const Pattern>::value) &&
                   (re_std::internal::is_joined_common<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator<is_const<Base>::value>
    end() const
    {
        return iterator<true>(*this, ranges::end(m_base));
    }

    /**
     * @brief Gives the end of a const one, where one has none.
     *
     * @return a sentinel.
     */
    template<typename Base = const View,
             typename enable_if<
                 ( (re_std::internal::is_const_joined_with<
                     Base,
                     const Pattern>::value) &&
                   (!re_std::internal::is_joined_common<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    sentinel<is_const<Base>::value>
    end() const
    {
        return sentinel<true>(*this);
    }

private:
    // outer_cache, inner_cache
    //   type: room for the iterator over ranges that are gone through once, and
    // for a range that is made as it is given; none, where there is no need.
    typedef typename conditional<
        re_std::internal::is_forward_range<View>::value,
        re_std::internal::no_cache,
        re_std::internal::non_propagating_cache<iterator_t<View> > >::type
        outer_cache;
    typedef typename conditional<
        is_reference<range_reference_t<View> >::value,
        re_std::internal::no_cache,
        re_std::internal::non_propagating_cache<
            typename remove_cv<range_reference_t<View> >::type> >::type
        inner_cache;

    View        m_base;
    outer_cache m_outer;
    inner_cache m_inner;
    Pattern     m_pattern;
};

// join_with_view::iterator
//   class: an iterator of the view.
template<typename View,
         typename Pattern>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value)     &&
              (re_std::internal::is_view<Pattern>::value)  &&
              (re_std::internal::is_joined_with<View, Pattern>::value))
#endif
template<bool IsConst>
class join_with_view<View, Pattern>::iterator
    : public re_std::internal::category_member<
          (re_std::internal::joins_as<
               re_std::internal::maybe_const<IsConst, View> >::value >= 1),
          re_std::internal::join_with_category<
              re_std::internal::maybe_const<IsConst, View>,
              re_std::internal::maybe_const<IsConst, Pattern> >>
{
    // Parent, Base, Between
    //   type: the view, and the two that it is made of, const or not.
    typedef re_std::internal::maybe_const<IsConst, join_with_view> Parent;
    typedef re_std::internal::maybe_const<IsConst, View>           Base;
    typedef re_std::internal::maybe_const<IsConst, Pattern>        Between;

    // inner_iter, pattern_iter, kept_range, inner_range
    //   type: an iterator over the elements of one of the ranges, and over what
    // is between two; and a range.
    typedef iterator_t<range_reference_t<Base> > inner_iter;
    typedef iterator_t<Between>                  pattern_iter;
    typedef typename remove_cv<
        typename remove_reference<
            range_reference_t<Base> >::type>::type kept_range;
    typedef typename conditional<
        is_reference<range_reference_t<Base> >::value,
        typename remove_reference<range_reference_t<Base> >::type,
        kept_range>::type inner_range;

    // types
    //   type: what the elements of both are given as.
    typedef re_std::internal::concat_types<
        void,
        range_reference_t<Base>,
        Between> types;

    // is_kept, is_there
    //   type: whether the iterator over the ranges is in this one, and not in
    // the view, as it is where they are gone through once; whether the ranges
    // are there, or are made as they are given.
    typedef re_std::internal::is_forward_range<Base> is_kept;
    typedef is_reference<range_reference_t<Base> >   is_there;

    template<bool>
    friend class iterator;

    friend join_with_view;

    template<bool>
    friend class sentinel;

public:
    // iterator_concept
    //   type: how it goes: backwards or more than once, where the ranges are
    // there and they, the view and the pattern do.
    typedef typename re_std::internal::way_tag<
        re_std::internal::joins_with_as<Base, Between>::value>::type
        iterator_concept;

    // value_type, difference_type, reference, pointer
    //   type: the elements', and the distance's between two; and what is given.
    typedef typename types::value_type value_type;
    typedef typename common_type<
        range_difference_t<Base>,
        range_difference_t<range_reference_t<Base> >,
        range_difference_t<Between> >::type
        difference_type;
    typedef typename types::reference reference;
    typedef void pointer;

    /**
     * @brief Makes one of nothing.
     */
    RE_STD_CONSTEXPR
    iterator() noexcept(
        ( (is_nothrow_default_constructible<
            outer_iter>::value) &&
          (is_nothrow_default_constructible<
            either_iter>::value) ))
        : m_outer(),
          m_inner(),
          m_parent(nullptr)
    {}

    /**
     * @brief Makes one of a const view of one of the view.
     *
     * @param[in] _other  the other one.
     */
    template<bool WasConst,
             typename enable_if<
                 ( (IsConst)                                &&
                   (!WasConst)                              &&
                   (is_convertible<iterator_t<View>,
                                iterator_t<Base> >::value)  &&
                   (is_convertible<iterator_t<range_reference_t<View> >,
                                inner_iter>::value)         &&
                   (is_convertible<iterator_t<Pattern>,
                                pattern_iter>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator(
        iterator<WasConst> _other
    )
        : m_outer(re_std::move(_other.m_outer)),
          m_inner(taken(_other.m_inner)),
          m_parent(_other.m_parent)
    {}

    /**
     * @brief Gives the element.
     *
     * @return what the range's iterator gives, or the pattern's.
     */
    RE_STD_CONSTEXPR_CPP14
    reference
    operator*() const
    {
        if (m_inner.index() == 0)
        {
            return *re_std::get<0>(m_inner);
        }

        return *re_std::get<1>(m_inner);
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
        if (m_inner.index() == 0)
        {
            ++re_std::get<0>(m_inner);
        }
        else
        {
            ++re_std::get<1>(m_inner);
        }

        satisfy();

        return *this;
    }

    /**
     * @brief Goes to the next element.
     *
     * @return one that is where this one was.
     */
    template<typename Held = Base,
             typename enable_if<
                 (re_std::internal::joins_with_as<Held, Between>::value >= 1),
                 int>::type = 0>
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
     * @brief Goes to the next element, of a range that is read once.
     */
    template<typename Held = Base,
             typename enable_if<
                 !(re_std::internal::joins_with_as<Held, Between>::value >= 1),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    void
    operator++(
        int
    )
    {
        ++*this;

        return;
    }

    /**
     * @brief Goes back to the element before.
     *
     * @return *this.
     */
    template<typename Held = Base,
             typename enable_if<
                 (re_std::internal::joins_with_as<Held, Between>::value >= 2),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator--()
    {
        if (m_outer == ranges::end(m_parent->m_base))
        {
            --m_outer;
            m_inner.template emplace<1>(ranges::end(inner(is_there())));
        }

        while (is_at_begin())
        {
            if (m_inner.index() == 0)
            {
                --m_outer;
                m_inner.template emplace<1>(ranges::end(inner(is_there())));
            }
            else
            {
                m_inner.template emplace<0>(ranges::end(m_parent->m_pattern));
            }
        }

        if (m_inner.index() == 0)
        {
            --re_std::get<0>(m_inner);
        }
        else
        {
            --re_std::get<1>(m_inner);
        }

        return *this;
    }

    /**
     * @brief Goes back to the element before.
     *
     * @return one that is where this one was.
     */
    template<typename Held = Base,
             typename enable_if<
                 (re_std::internal::joins_with_as<Held, Between>::value >= 2),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator
    operator--(
        int
    )
    {
        iterator old(*this);

        --*this;

        return old;
    }

    /**
     * @brief Says whether two iterators are at the same element.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if they are.
     */
    template<typename Held = Base,
             typename enable_if<
                 ( (re_std::internal::is_forward_range<Held>::value)  &&
                   (is_reference<range_reference_t<Held> >::value)    &&
                   (re_std::internal::compares_equal<
                        iterator_t<range_reference_t<Held> >,
                        iterator_t<range_reference_t<Held> > >::value) ),
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const iterator& _a,
        const iterator& _b
    )
    {
        return ( (static_cast<bool>(_a.m_outer == _b.m_outer)) &&
                 (static_cast<bool>(_a.m_inner == _b.m_inner)) );
    }

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says whether two iterators are not.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return the opposite.
     */
    template<typename Held = Base,
             typename enable_if<
                 ( (re_std::internal::is_forward_range<Held>::value)  &&
                   (is_reference<range_reference_t<Held> >::value)    &&
                   (re_std::internal::compares_equal<
                        iterator_t<range_reference_t<Held> >,
                        iterator_t<range_reference_t<Held> > >::value) ),
                 int>::type = 0>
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

    /**
     * @brief Gives the element, to be moved from.
     *
     * @param[in] _at  the iterator.
     * @return what the range's own iter_move gives, or the pattern's.
     */
    friend RE_STD_CONSTEXPR_CPP14
    typename types::rvalue_reference
    iter_move(
        const iterator& _at
    )
    {
        if (_at.m_inner.index() == 0)
        {
            return ranges::iter_move(re_std::get<0>(_at.m_inner));
        }

        return ranges::iter_move(re_std::get<1>(_at.m_inner));
    }

    /**
     * @brief Exchanges two elements.
     *
     * @param[in] _a  an iterator to the one.
     * @param[in] _b  an iterator to the other.
     */
    template<typename Held = inner_iter,
             typename Other = pattern_iter,
             typename enable_if<
                 re_std::internal::is_indirectly_swappable<Held, Other>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR_CPP14
    void
    iter_swap(
        const iterator& _a,
        const iterator& _b
    )
    {
        switch ( (_a.m_inner.index() * 2) + _b.m_inner.index() )
        {
            case 0:
                ranges::iter_swap(re_std::get<0>(_a.m_inner),
                                  re_std::get<0>(_b.m_inner));
                break;

            case 1:
                ranges::iter_swap(re_std::get<0>(_a.m_inner),
                                  re_std::get<1>(_b.m_inner));
                break;

            case 2:
                ranges::iter_swap(re_std::get<1>(_a.m_inner),
                                  re_std::get<0>(_b.m_inner));
                break;

            default:
                ranges::iter_swap(re_std::get<1>(_a.m_inner),
                                  re_std::get<1>(_b.m_inner));
                break;
        }

        return;
    }

private:
    /**
     * @brief Makes one of a view and where it is among the ranges.
     *
     * @param[in,out] _parent  the view.
     * @param[in]     _outer   where.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator(
        Parent&          _parent,
        iterator_t<Base> _outer
    )
        : m_outer(re_std::move(_outer)),
          m_inner(),
          m_parent(re_std::addressof(_parent))
    {
        if (outer(is_kept()) != ranges::end(m_parent->m_base))
        {
            m_inner.template emplace<1>(ranges::begin(updated(is_there())));
            satisfy();
        }
    }

    /**
     * @brief Makes one of a view that has the iterator over the ranges itself.
     *
     * @param[in,out] _parent  the view.
     */
    RE_STD_CONSTEXPR_CPP14 explicit
    iterator(
        Parent& _parent
    )
        : m_outer(),
          m_inner(),
          m_parent(re_std::addressof(_parent))
    {
        if (outer(is_kept()) != ranges::end(m_parent->m_base))
        {
            m_inner.template emplace<1>(ranges::begin(updated(is_there())));
            satisfy();
        }
    }

    // no_outer
    //   struct: what is in the place of the iterator over the ranges, where the
    // view has it.
    struct no_outer
    {};

    // outer_iter, either_iter
    //   type: the iterator over the ranges, or nothing; and one into the
    // pattern or into a range.
    typedef typename conditional<is_kept::value,
                                 iterator_t<Base>,
                                 no_outer>::type outer_iter;
    typedef variant<pattern_iter, inner_iter>    either_iter;

    /**
     * @brief Takes over where an iterator of the view is, for one of a const
     *        view.
     *
     * @param[in] _other  where that is.
     * @return the same.
     */
    template<typename Either>
    static RE_STD_CONSTEXPR_CPP14
    either_iter
    taken(
        Either& _other
    )
    {
        if (_other.index() == 0)
        {
            return either_iter(in_place_index_t<0>(),
                               re_std::move(re_std::get<0>(_other)));
        }

        return either_iter(in_place_index_t<1>(),
                           re_std::move(re_std::get<1>(_other)));
    }

    /**
     * @brief Gives the iterator over the ranges: this one's.
     *
     * @return a reference to it.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    iterator_t<Base>&
    outer(
        true_type
    )
    {
        return m_outer;
    }

    /**
     * @brief Gives the iterator over the ranges: the view's.
     *
     * @return a reference to it.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    iterator_t<Base>&
    outer(
        false_type
    )
    {
        return *m_parent->m_outer;
    }

    /**
     * @brief The same, of a const one.
     *
     * @return a reference to it.
     */
    template<typename = void>
    RE_STD_CONSTEXPR
    const iterator_t<Base>&
    outer(
        true_type
    ) const
    {
        return m_outer;
    }

    /**
     * @brief The same, of a const one.
     *
     * @return a reference to it.
     */
    template<typename = void>
    RE_STD_CONSTEXPR
    const iterator_t<Base>&
    outer(
        false_type
    ) const
    {
        return *m_parent->m_outer;
    }

    /**
     * @brief Gives the range that it is in, which is there.
     *
     * @return a reference to it.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    inner_range&
    inner(
        true_type
    )
    {
        range_reference_t<Base> range = *outer(is_kept());

        return range;
    }

    /**
     * @brief Gives the range that it is in, which the view keeps.
     *
     * @return a reference to it.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    inner_range&
    inner(
        false_type
    )
    {
        return *m_parent->m_inner;
    }

    /**
     * @brief Gives the range that it goes into, which is there.
     *
     * @return a reference to it.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    inner_range&
    updated(
        true_type
    )
    {
        return inner(true_type());
    }

    /**
     * @brief Has the view keep the range that it goes into.
     *
     * @return a reference to it.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    inner_range&
    updated(
        false_type
    )
    {
        return m_parent->m_inner.emplace_deref(outer(is_kept()));
    }

    /**
     * @brief Goes on, where it is at an end: from a range into the pattern, and
     *        from that into the next range.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    satisfy()
    {
        while (true)
        {
            if (m_inner.index() == 0)
            {
                if (re_std::get<0>(m_inner) != ranges::end(m_parent->m_pattern))
                {
                    break;
                }

                m_inner.template emplace<1>(ranges::begin(updated(is_there())));
            }
            else
            {
                if (re_std::get<1>(m_inner) != ranges::end(inner(is_there())))
                {
                    break;
                }

                if (++outer(is_kept()) == ranges::end(m_parent->m_base))
                {
                    // so that two are equal there
                    forget(is_there());
                    break;
                }

                m_inner.template emplace<0>(ranges::begin(m_parent->m_pattern));
            }
        }

        return;
    }

    /**
     * @brief Has no iterator into a range at the end.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    void
    forget(
        true_type
    )
    {
        m_inner.template emplace<0>();

        return;
    }

    /**
     * @brief Leaves it, where none are compared.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    void
    forget(
        false_type
    )
    {
        return;
    }

    /**
     * @brief Says whether it is at the first element of the range or the
     *        pattern that it is in.
     *
     * @return true if it is.
     */
    RE_STD_CONSTEXPR_CPP14
    bool
    is_at_begin()
    {
        if (m_inner.index() == 0)
        {
            return static_cast<bool>(re_std::get<0>(m_inner) ==
                                     ranges::begin(m_parent->m_pattern));
        }

        return static_cast<bool>(re_std::get<1>(m_inner) ==
                                 ranges::begin(inner(is_there())));
    }

    outer_iter  m_outer;
    either_iter m_inner;
    Parent*     m_parent;
};

// join_with_view::sentinel
//   class: the end, where that is no iterator.
template<typename View,
         typename Pattern>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value)     &&
              (re_std::internal::is_view<Pattern>::value)  &&
              (re_std::internal::is_joined_with<View, Pattern>::value))
#endif
template<bool IsConst>
class join_with_view<View, Pattern>::sentinel
{
    // Parent, Base
    //   type: the view, and the view of ranges that it is made of, const or
    // not.
    typedef re_std::internal::maybe_const<IsConst, join_with_view> Parent;
    typedef re_std::internal::maybe_const<IsConst, View>           Base;

    template<bool>
    friend class sentinel;

    friend join_with_view;

public:
    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = sentinel_t<Base>,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    sentinel() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_end()
    {}

    /**
     * @brief Makes one of a const view of one of the view.
     *
     * @param[in] _other  the other one.
     */
    template<bool WasConst,
             typename enable_if<
                 ( (IsConst)    &&
                   (!WasConst)  &&
                   (is_convertible<sentinel_t<View>,
                                sentinel_t<Base> >::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    sentinel(
        sentinel<WasConst> _other
    )
        : m_end(re_std::move(_other.m_end))
    {}

    /**
     * @brief Says whether an iterator is at the end.
     *
     * @param[in] _a  the iterator.
     * @param[in] _b  the end.
     * @return true if it is.
     */
    template<bool OtherConst,
             typename enable_if<
                 re_std::internal::is_sentinel_for<
                     sentinel_t<Base>,
                     iterator_t<re_std::internal::maybe_const<
                         OtherConst,
                         View> > >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const iterator<OtherConst>& _a,
        const sentinel&             _b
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
    template<bool OtherConst,
             typename enable_if<
                 re_std::internal::is_sentinel_for<
                     sentinel_t<Base>,
                     iterator_t<re_std::internal::maybe_const<
                         OtherConst,
                         View> > >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const sentinel&             _a,
        const iterator<OtherConst>& _b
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
    template<bool OtherConst,
             typename enable_if<
                 re_std::internal::is_sentinel_for<
                     sentinel_t<Base>,
                     iterator_t<re_std::internal::maybe_const<
                         OtherConst,
                         View> > >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator!=(
        const iterator<OtherConst>& _a,
        const sentinel&             _b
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
    template<bool OtherConst,
             typename enable_if<
                 re_std::internal::is_sentinel_for<
                     sentinel_t<Base>,
                     iterator_t<re_std::internal::maybe_const<
                         OtherConst,
                         View> > >::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator!=(
        const sentinel&             _a,
        const iterator<OtherConst>& _b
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
        Parent& _parent
    )
        : m_end(ranges::end(_parent.m_base))
    {}

    /**
     * @brief Says whether an iterator is past the last of the ranges.
     *
     * @param[in] _at  the iterator.
     * @return true if it is.
     */
    template<bool OtherConst>
    RE_STD_CONSTEXPR
    bool
    is_at(
        const iterator<OtherConst>& _at
    ) const
    {
        return static_cast<bool>(
            _at.outer(typename iterator<OtherConst>::is_kept()) == m_end);
    }

    sentinel_t<Base> m_end;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Range,
         typename Pattern>
join_with_view(
    Range&&,
    Pattern&&
) -> join_with_view<views::all_t<Range>, views::all_t<Pattern> >;

template<typename Range>
join_with_view(
    Range&&,
    range_value_t<range_reference_t<Range> >
) -> join_with_view<
         views::all_t<Range>,
         single_view<range_value_t<range_reference_t<Range> > > >;

#endif

}  // ranges

using ranges::join_with_view;

namespace internal
{

    // join_with_made
    //   trait: what views::join_with makes of a Range and what is Given with
    // it: nothing here.
    template<typename Range,
             typename Given,
             int      Way>
    struct join_with_made
    {};

    // join_with_made<Range, Given, 1>
    //   trait: a view of the range and of the pattern.
    template<typename Range,
             typename Given>
    struct join_with_made<Range, Given, 1>
        : type_identity<ranges::join_with_view<ranges::views::all_t<Range>,
                                               ranges::views::all_t<Given> > >
    {};

    // join_with_made<Range, Given, 2>
    //   trait: a view of the range, and of the one element that is given.
    template<typename Range,
             typename Given>
    struct join_with_made<Range, Given, 2>
        : type_identity<ranges::join_with_view<
              ranges::views::all_t<Range>,
              ranges::single_view<ranges::range_value_t<
                  ranges::range_reference_t<Range> > > > >
    {};

    // is_join_pattern
    //   trait: whether what is Given is itself a pattern for a Range.
    template<typename Range,
             typename Given,
             bool     IsRange = ( (is_viewable_range<Range>::value) &&
                                  (is_viewable_range<Given>::value) )>
    struct is_join_pattern
        : false_type
    {};

    // is_join_pattern<Range, Given, true>
    //   trait: asks.
    template<typename Range,
             typename Given>
    struct is_join_pattern<Range, Given, true>
        : is_joined_with<ranges::views::all_t<Range>,
                         ranges::views::all_t<Given> >
    {};

    // is_join_element
    //   trait: whether what is Given becomes an element of the ranges in a
    // Range.
    template<typename Range,
             typename Given,
             bool     IsRange = ( (is_viewable_range<Range>::value) &&
                                  (is_range_of_ranges<Range>::value) )>
    struct is_join_element
        : false_type
    {};

    // is_join_element<Range, Given, true>
    //   trait: asks.
    template<typename Range,
             typename Given>
    struct is_join_element<Range, Given, true>
        : is_convertible<Given,
                         ranges::range_value_t<
                             ranges::range_reference_t<Range> > >
    {};

    // join_with_way
    //   trait: which of the two views it is: 1 of a pattern, 2 of an element, 0
    // none.
    template<typename Range,
             typename Given>
    struct join_with_way
        : integral_constant<
              int,
              ( is_join_pattern<Range, Given>::value
                ? 1
                : ( is_join_element<Range, Given>::value ? 2 : 0 ) )>
    {};

    // join_with_fn
    //   struct: views::join_with.
    struct join_with_fn
    {
        /**
         * @brief Makes a view of the elements of the ranges that a range gives,
         *        with others between two.
         *
         * @param[in] _range    the range, forwarded.
         * @param[in] _between  a range of what is given between two, or the one
         *                      element, forwarded.
         * @return the view.
         */
        template<typename Range,
                 typename Given>
        RE_STD_CONSTEXPR
        typename join_with_made<Range,
                                Given,
                                join_with_way<Range, Given>::value>::type
        operator()(
            Range&& _range,
            Given&& _between
        ) const
        {
            return of(re_std::forward<Range>(_range),
                      re_std::forward<Given>(_between),
                      integral_constant<int,
                                        join_with_way<Range, Given>::value>());
        }

        /**
         * @brief Keeps what is given between two, for a range that comes after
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
        adaptor_bound_to<join_with_fn, Given>
        operator()(
            Given&& _between
        ) const
        {
            return adaptor_bound_to<join_with_fn, Given>(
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
        typename join_with_made<Range, Given, 1>::type
        of(
            Range&& _range,
            Given&& _between,
            integral_constant<int, 1>
        )
        {
            return typename join_with_made<Range, Given, 1>::type(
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
        typename join_with_made<Range, Given, 2>::type
        of(
            Range&& _range,
            Given&& _between,
            integral_constant<int, 2>
        )
        {
            return typename join_with_made<Range, Given, 2>::type(
                re_std::forward<Range>(_range),
                re_std::forward<Given>(_between));
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // join_with
    //   object: makes a view of the elements of the ranges that a range gives,
    // with others between two.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::join_with_fn join_with{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_JOIN_WITH_VIEW_HPP
