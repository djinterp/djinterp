/*******************************************************************************
* djinterp [re_std]                                                join_view.hpp
*
* join_view, and views::join:
*   The elements of the ranges that a range gives, as one: the letters of words.
* The ranges may be there, as those of a vector of vectors and those of an array
* of arrays, or be made as they are given.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::join_view and re_std::views::join,
* part of re_std's <ranges>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/join_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_JOIN_VIEW_HPP
#define RE_STD_RANGES_JOIN_VIEW_HPP 1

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
#include "../optional/optional.hpp"           // optional
#include "../optional/optional_equal.hpp"     // == of two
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
#include "./range_reference_t.hpp"            // range_reference_t
#include "./range_value_t.hpp"                // range_value_t
#include "./ranges_access.hpp"                // ranges::begin, end, size
#include "./sentinel_t.hpp"                   // sentinel_t
#include "./view_interface.hpp"               // view_interface
#include "./view_iterator_tags.hpp"           // the tags of a view's iterators


namespace re_std
{

namespace internal
{

    // is_range_of_ranges
    //   trait: whether what a Range's iterators give are ranges.
    template<typename Range,
             bool     IsRead = is_input_range<Range>::value>
    struct is_range_of_ranges
        : false_type
    {};

    // is_range_of_ranges<Range, true>
    //   trait: asks.
    template<typename Range>
    struct is_range_of_ranges<Range, true>
        : is_input_range<ranges::range_reference_t<Range> >
    {};

    // joins_as
    //   trait: how an iterator over the elements of the ranges in a Base goes,
    // as a number: 2 backwards as well, 1 more than once, 0 once.
    template<typename Base,
             bool     IsThere = is_reference<
                 ranges::range_reference_t<Base> >::value>
    struct joins_as
        : integral_constant<int, 0>
    {};

    // joins_as<Base, true>
    //   trait: where the ranges are there.
    template<typename Base>
    struct joins_as<Base, true>
        : integral_constant<
              int,
              ( ( (is_bidirectional_range<Base>::value)           &&
                  (is_bidirectional_range<
                       ranges::range_reference_t<Base> >::value)  &&
                  (is_common_range<
                       ranges::range_reference_t<Base> >::value) )
                ? 2
                : ( ( (is_forward_range<Base>::value) &&
                      (is_forward_range<
                           ranges::range_reference_t<Base> >::value) )
                    ? 1
                    : 0 ) )>
    {};

    // is_const_joined
    //   trait: whether a const view of ranges is one whose elements are gone
    // through more than once, and there.
    template<typename Base,
             bool     IsForward = is_forward_range<Base>::value>
    struct is_const_joined
        : false_type
    {};

    // is_const_joined<Base, true>
    //   trait: asks of what its iterators give.
    template<typename Base>
    struct is_const_joined<Base, true>
        : conjunction<
              is_reference<ranges::range_reference_t<Base> >,
              is_input_range<ranges::range_reference_t<Base> > >
    {};

    // is_joined_common
    //   trait: whether such a view has an iterator for its end.
    template<typename Base,
             bool     IsForward = is_forward_range<Base>::value>
    struct is_joined_common
        : false_type
    {};

    // is_joined_common<Base, true>
    //   trait: asks of the view and of the ranges.
    template<typename Base>
    struct is_joined_common<Base, true>
        : conjunction<is_common_range<Base>,
                      is_reference<ranges::range_reference_t<Base> >,
                      is_forward_range<ranges::range_reference_t<Base> >,
                      is_common_range<ranges::range_reference_t<Base> > >
    {};

    // way_tag
    //   trait: std's tag for such a number.
    template<int Way>
    struct way_tag
        : type_identity<
              typename conditional<
                  (Way == 2),
                  std_bidirectional_tag,
                  typename conditional<(Way == 1),
                                       std_forward_tag,
                                       std_input_tag>::type>::type>
    {};

    // way_of_category
    //   trait: the number of a category of C++17.
    template<typename Category>
    struct way_of_category
        : integral_constant<
              int,
              ( is_base_of<std_bidirectional_tag, Category>::value
                ? 2
                : ( is_base_of<std_forward_tag, Category>::value ? 1 : 0 ) )>
    {};

    // join_category
    //   trait: the category of such an iterator: by those of the two that it
    // goes by.
    template<typename Base>
    struct join_category
    {
    private:
        // the number of each, and whether the ranges have an iterator for the
        // end
        static constexpr int outer = way_of_category<
            typename category_of<ranges::iterator_t<Base> >::type>::value;
        static constexpr int inner = way_of_category<
            typename category_of<ranges::iterator_t<
                ranges::range_reference_t<Base> > >::type>::value;
        static constexpr int least = ( (outer < inner) ? outer : inner );

    public:
        // type
        //   type: the tag.
        typedef typename way_tag<
            ( ( (least == 2) &&
                (!is_common_range<ranges::range_reference_t<Base> >::value) )
              ? 1
              : least )>::type type;
    };

}  // internal

namespace ranges
{

// join_view
//   class: the elements of the ranges that a View gives, one range after the
// other.
template<typename View>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_range_of_ranges<View>::value))
#endif
class join_view
    : public view_interface<join_view<View> >
{
    static_assert(re_std::internal::is_view<View>::value,
        "re_std::ranges: a view is made of a view; views::all makes one of a "
        "range");

    static_assert( ( (re_std::internal::is_input_range<View>::value) &&
                     (re_std::internal::is_input_range<
                          range_reference_t<View> >::value) ),
        "re_std::ranges::join_view: the elements of the view are ranges");

    template<bool IsConst>
    class iterator;

    template<bool IsConst>
    class sentinel;

public:
    /**
     * @brief Makes one of nothing.
     */
    template<typename Held = View,
             typename enable_if<is_default_constructible<Held>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    join_view() noexcept(is_nothrow_default_constructible<Held>::value)
        : m_base(),
          m_outer(),
          m_inner()
    {}

    /**
     * @brief Makes one of a view of ranges.
     *
     * @param[in] _base  the view.
     */
    RE_STD_CONSTEXPR explicit
    join_view(
        View _base
    )
        : m_base(re_std::move(_base)),
          m_outer(),
          m_inner()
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
    iterator<( (re_std::internal::is_simple_view<Base>::value) &&
               (is_reference<range_reference_t<Base> >::value) )>
    begin()
    {
        return iterator<( (re_std::internal::is_simple_view<Base>::value) &&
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
                 re_std::internal::is_const_joined<Base>::value,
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
    iterator<re_std::internal::is_simple_view<Base>::value>
    end()
    {
        return iterator<re_std::internal::is_simple_view<Base>::value>(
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
    sentinel<re_std::internal::is_simple_view<Base>::value>
    end()
    {
        return sentinel<re_std::internal::is_simple_view<Base>::value>(*this);
    }

    /**
     * @brief Gives the end of a const one, as an iterator, where the view and
     *        the ranges have one.
     *
     * @return an iterator.
     */
    template<typename Base = const View,
             typename enable_if<
                 ( (re_std::internal::is_const_joined<Base>::value) &&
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
                 ( (re_std::internal::is_const_joined<Base>::value) &&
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
};

// join_view::iterator
//   class: an iterator of the view.
template<typename View>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_range_of_ranges<View>::value))
#endif
template<bool IsConst>
class join_view<View>::iterator
    : public re_std::internal::category_member<
          (re_std::internal::joins_as<
               re_std::internal::maybe_const<IsConst, View> >::value >= 1),
          re_std::internal::join_category<
              re_std::internal::maybe_const<IsConst, View> >>
{
    // Parent, Base
    //   type: the view, and the view that it is made of, const or not.
    typedef re_std::internal::maybe_const<IsConst, join_view> Parent;
    typedef re_std::internal::maybe_const<IsConst, View>      Base;

    // inner_iter
    //   type: an iterator over the elements of one of the ranges.
    typedef iterator_t<range_reference_t<Base> > inner_iter;

    // is_kept, is_there
    //   type: whether the iterator over the ranges is in this one, and not in
    // the view, as it is where they are gone through once; whether the ranges
    // are there, or are made as they are given.
    typedef re_std::internal::is_forward_range<Base> is_kept;
    typedef is_reference<range_reference_t<Base> >   is_there;

    template<bool>
    friend class iterator;

    friend join_view;

    template<bool>
    friend class sentinel;

public:
    // iterator_concept
    //   type: how it goes: backwards or more than once, where the ranges are
    // there and both they and the view do.
    typedef typename re_std::internal::way_tag<
        re_std::internal::joins_as<Base>::value>::type
        iterator_concept;

    // value_type, difference_type, reference, pointer
    //   type: the elements', and the distance's between two; and what is given.
    typedef range_value_t<range_reference_t<Base> > value_type;
    typedef typename common_type<
        range_difference_t<Base>,
        range_difference_t<range_reference_t<Base> > >::type
        difference_type;
    typedef range_reference_t<range_reference_t<Base> > reference;
    typedef typename re_std::internal::pointer_of<inner_iter>::type
        pointer;

    /**
     * @brief Makes one of nothing.
     */
    RE_STD_CONSTEXPR
    iterator() noexcept(
        is_nothrow_default_constructible<
            outer_iter>::value)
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
                                inner_iter>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    iterator(
        iterator<WasConst> _other
    )
        : m_outer(re_std::move(_other.m_outer)),
          m_inner(re_std::move(_other.m_inner)),
          m_parent(_other.m_parent)
    {}

    /**
     * @brief Gives the element.
     *
     * @return what the range's iterator gives.
     */
    RE_STD_CONSTEXPR
    reference
    operator*() const
    {
        return **m_inner;
    }

    /**
     * @brief Gives the range's iterator, for its ->.
     *
     * @return a copy of it.
     */
    template<typename Held = inner_iter,
             typename enable_if<
                 ( (re_std::internal::has_arrow<Held>::value) &&
                   (re_std::internal::is_copyable<Held>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    Held
    operator->() const
    {
        return *m_inner;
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
        if (is_past(is_there()))
        {
            ++outer(is_kept());
            satisfy();
        }

        return *this;
    }

    /**
     * @brief Goes to the next element.
     *
     * @return one that is where this one was.
     */
    template<typename Held = Base,
             typename enable_if<
                 (re_std::internal::joins_as<Held>::value >= 1),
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
                 !(re_std::internal::joins_as<Held>::value >= 1),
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
                 (re_std::internal::joins_as<Held>::value >= 2),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator--()
    {
        if (m_outer == ranges::end(m_parent->m_base))
        {
            go_back();
        }

        while (is_at_begin())
        {
            go_back();
        }

        --*m_inner;

        return *this;
    }

    /**
     * @brief Goes back to the element before.
     *
     * @return one that is where this one was.
     */
    template<typename Held = Base,
             typename enable_if<
                 (re_std::internal::joins_as<Held>::value >= 2),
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
     * @return what the range's own iter_move gives.
     */
    friend RE_STD_CONSTEXPR
    iter_rvalue_reference_t<inner_iter>
    iter_move(
        const iterator& _at
    ) noexcept(
        noexcept(ranges::iter_move(
            re_std::declval<const inner_iter&>())))
    {
        return ranges::iter_move(*_at.m_inner);
    }

    /**
     * @brief Exchanges two elements.
     *
     * @param[in] _a  an iterator to the one.
     * @param[in] _b  an iterator to the other.
     */
    template<typename Held = inner_iter,
             typename enable_if<
                 re_std::internal::is_indirectly_swappable<Held>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR_CPP14
    void
    iter_swap(
        const iterator& _a,
        const iterator& _b
    ) noexcept(
        noexcept(ranges::iter_swap(
            re_std::declval<const Held&>(),
            re_std::declval<const Held&>())))
    {
        ranges::iter_swap(*_a.m_inner, *_b.m_inner);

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
        satisfy();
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
        satisfy();
    }

    // no_outer
    //   struct: what is in the place of the iterator over the ranges, where the
    // view has it.
    struct no_outer
    {};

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
     * @brief Goes into the first range from here on that has an element, or to
     *        the end.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    satisfy()
    {
        for (; outer(is_kept()) != ranges::end(m_parent->m_base);
             ++outer(is_kept()))
        {
            if (enters(is_there()))
            {
                return;
            }
        }

        forget(is_there());

        return;
    }

    /**
     * @brief Goes to the begin of a range that is there.
     *
     * @return true if it has an element.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    bool
    enters(
        true_type
    )
    {
        range_reference_t<Base> range = *outer(is_kept());

        m_inner.emplace(ranges::begin(range));

        return static_cast<bool>(*m_inner != ranges::end(range));
    }

    /**
     * @brief Has the view keep a range that is made, and goes to its begin.
     *
     * @return true if it has an element.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    bool
    enters(
        false_type
    )
    {
        typedef typename remove_cv<range_reference_t<Base> >::type range_type;

        range_type& range = m_parent->m_inner.emplace_deref(outer(is_kept()));

        m_inner.emplace(ranges::begin(range));

        return static_cast<bool>(*m_inner != ranges::end(range));
    }

    /**
     * @brief Has no iterator into a range at the end, so that two are equal
     *        there.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    void
    forget(
        true_type
    )
    {
        m_inner.reset();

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
     * @brief Goes to the next element of a range that is there.
     *
     * @return true if there is none.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    bool
    is_past(
        true_type
    )
    {
        range_reference_t<Base> range = *outer(is_kept());

        ++*m_inner;

        return static_cast<bool>(*m_inner == ranges::end(range));
    }

    /**
     * @brief Goes to the next element of a range that the view keeps.
     *
     * @return true if there is none.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    bool
    is_past(
        false_type
    )
    {
        ++*m_inner;

        return static_cast<bool>(*m_inner == ranges::end(*m_parent->m_inner));
    }

    /**
     * @brief Goes to the end of the range before.
     */
    RE_STD_CONSTEXPR_CPP14
    void
    go_back()
    {
        --m_outer;

        range_reference_t<Base> range = *m_outer;

        m_inner.emplace(ranges::end(range));

        return;
    }

    /**
     * @brief Says whether it is at the first element of its range.
     *
     * @return true if it is.
     */
    RE_STD_CONSTEXPR_CPP14
    bool
    is_at_begin()
    {
        range_reference_t<Base> range = *m_outer;

        return static_cast<bool>(*m_inner == ranges::begin(range));
    }

    // outer_iter
    //   type: the iterator over the ranges, or nothing.
    typedef typename conditional<is_kept::value,
                                 iterator_t<Base>,
                                 no_outer>::type outer_iter;

    outer_iter           m_outer;
    optional<inner_iter> m_inner;
    Parent*              m_parent;
};

// join_view::sentinel
//   class: the end, where that is no iterator.
template<typename View>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value) &&
              (re_std::internal::is_range_of_ranges<View>::value))
#endif
template<bool IsConst>
class join_view<View>::sentinel
{
    // Parent, Base
    //   type: the view, and the view that it is made of, const or not.
    typedef re_std::internal::maybe_const<IsConst, join_view> Parent;
    typedef re_std::internal::maybe_const<IsConst, View>      Base;

    template<bool>
    friend class sentinel;

    friend join_view;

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

template<typename Range>
explicit join_view(
    Range&&
) -> join_view<views::all_t<Range> >;

#endif

}  // ranges

using ranges::join_view;

namespace internal
{

    // join_fn
    //   struct: views::join.
    struct join_fn
        : ranges::range_adaptor_closure<join_fn>
    {
        /**
         * @brief Makes a view of the elements of the ranges that a range gives.
         *
         * @param[in] _range  the range, forwarded.
         * @return the view.
         */
        template<typename Range,
                 typename enable_if<
                     ( (is_viewable_range<Range>::value) &&
                       (is_range_of_ranges<
                           ranges::views::all_t<Range> >::value) ),
                     int>::type = 0>
        RE_STD_CONSTEXPR
        ranges::join_view<ranges::views::all_t<Range> >
        operator()(
            Range&& _range
        ) const
        {
            return ranges::join_view<ranges::views::all_t<Range> >(
                ranges::views::all(re_std::forward<Range>(_range)));
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // join
    //   object: makes a view of the elements of the ranges that a range gives.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::join_fn join{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_JOIN_VIEW_HPP
