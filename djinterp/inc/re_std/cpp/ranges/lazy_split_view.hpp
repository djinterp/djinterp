/*******************************************************************************
* djinterp [re_std]                                          lazy_split_view.hpp
*
* lazy_split_view, and views::lazy_split:
*   The parts of a range that a pattern, or one element, is between, each found
* as it is gone through: for a range that is read once as well, where the
* pattern has one element at most. Of a part no iterator but its first is at
* hand; split_view gives a subrange.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::lazy_split_view and
* re_std::views::lazy_split, part of re_std's <ranges>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/lazy_split_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_LAZY_SPLIT_VIEW_HPP
#define RE_STD_RANGES_LAZY_SPLIT_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // size_t
// re_std
#include "../functional/ranges_comparisons.hpp"  // ranges::equal_to
#include "../iterator/algorithm_requirements.hpp"  // is_indirectly_comparable
#include "../iterator/default_sentinel.hpp"   // default_sentinel_t
#include "../iterator/iter_move.hpp"          // ranges::iter_move
#include "../iterator/iter_swap.hpp"          // ranges::iter_swap
#include "../iterator/iterator_checks.hpp"    // is_sentinel_for and its kin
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
#include "./range_reference_t.hpp"            // range_reference_t
#include "./range_rvalue_reference_t.hpp"     // range_rvalue_reference_t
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

    // is_tiny_range
    //   trait: whether a type of range has one element at most, which is known
    // without an object of it: a single_view, an empty_view.
    template<typename Range,
             typename = void>
    struct is_tiny_range
        : false_type
    {};

    // is_tiny_range<Range, void_t<...>>
    //   trait: asks its static size.
    template<typename Range>
    struct is_tiny_range<
        Range,
        void_t<integral_constant<
            std::size_t,
            static_cast<std::size_t>(
                remove_reference<Range>::type::size())> > >
        : integral_constant<bool,
                            (remove_reference<Range>::type::size() <= 1)>
    {};

    // is_empty_pattern
    //   trait: whether a type of range has no element, which is known without
    // an object of it.
    template<typename Range,
             bool     IsTiny = is_tiny_range<Range>::value>
    struct is_empty_pattern
        : false_type
    {};

    // is_empty_pattern<Range, true>
    //   trait: asks its static size.
    template<typename Range>
    struct is_empty_pattern<Range, true>
        : integral_constant<bool,
                            (remove_reference<Range>::type::size() == 0)>
    {};

    // is_split_lazily
    //   trait: whether a Pattern is looked for among the elements of a Range
    // that may be read once: then the pattern is of one element at most.
    template<typename Range,
             typename Pattern,
             bool     AreRead = ( (is_input_range<Range>::value)      &&
                                  (is_forward_range<Pattern>::value)  &&
                                  ( (is_forward_range<Range>::value) ||
                                    (is_tiny_range<Pattern>::value) ) )>
    struct is_split_lazily
        : false_type
    {};

    // is_split_lazily<Range, Pattern, true>
    //   trait: asks whether the elements of the two are compared.
    template<typename Range,
             typename Pattern>
    struct is_split_lazily<Range, Pattern, true>
        : is_indirectly_comparable<ranges::iterator_t<Range>,
                                   ranges::iterator_t<Pattern>,
                                   ranges::equal_to>
    {};

    // lazy_part_category
    //   trait: the category of an iterator into a part: as the Base's, forward
    // at most.
    template<typename Base>
    struct lazy_part_category
        : conditional<
              is_base_of<std_forward_tag,
                         typename category_of<
                             ranges::iterator_t<Base> >::type>::value,
              std_forward_tag,
              typename category_of<ranges::iterator_t<Base> >::type>
    {};

}  // internal

namespace ranges
{

// lazy_split_view
//   class: the parts of a View that a Pattern is between, each found as it is
// gone through.
template<typename View,
         typename Pattern>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value)     &&
              (re_std::internal::is_view<Pattern>::value)  &&
              (re_std::internal::is_split_lazily<View, Pattern>::value))
#endif
class lazy_split_view
    : public view_interface<lazy_split_view<View, Pattern> >
{
    static_assert(re_std::internal::is_view<View>::value,
        "re_std::ranges: a view is made of a view; views::all makes one of a "
        "range");

    static_assert(re_std::internal::is_split_lazily<View, Pattern>::value,
        "re_std::ranges::lazy_split_view: the view's elements are compared "
        "with the pattern's, which has one at most where the view is read "
        "once");

    template<bool IsConst>
    class outer_iterator;

    template<bool IsConst>
    class inner_iterator;

    template<bool IsConst>
    class part;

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
    lazy_split_view() noexcept(
        ( (is_nothrow_default_constructible<Held>::value) &&
          (is_nothrow_default_constructible<Other>::value) ))
        : m_base(),
          m_pattern(),
          m_current()
    {}

    /**
     * @brief Makes one of a view and of what is between its parts.
     *
     * @param[in] _base     the view.
     * @param[in] _pattern  what is between two parts.
     */
    RE_STD_CONSTEXPR explicit
    lazy_split_view(
        View    _base,
        Pattern _pattern
    )
        : m_base(re_std::move(_base)),
          m_pattern(re_std::move(_pattern)),
          m_current()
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
    lazy_split_view(
        Range&&              _range,
        range_value_t<Range> _between
    )
        : m_base(views::all(re_std::forward<Range>(_range))),
          m_pattern(single_view<range_value_t<Range> >(
              re_std::move(_between))),
          m_current()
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
     * @brief Gives an iterator to the first part.
     *
     * @return the iterator.
     */
    template<typename Base = View,
             typename enable_if<
                 re_std::internal::is_forward_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    outer_iterator<( (re_std::internal::is_simple_view<Base>::value) &&
                     (re_std::internal::is_simple_view<Pattern>::value) )>
    begin()
    {
        return outer_iterator<( (
            re_std::internal::is_simple_view<Base>::value) &&
                                (re_std::internal::is_simple_view<
                                    Pattern>::value) )>(
            *this, ranges::begin(m_base));
    }

    /**
     * @brief Gives an iterator to the first part of what is read once; the view
     *        has the iterator over it.
     *
     * @return the iterator.
     */
    template<typename Base = View,
             typename enable_if<
                 !re_std::internal::is_forward_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    outer_iterator<is_const<Base>::value>
    begin()
    {
        m_current.emplace(ranges::begin(m_base));

        return outer_iterator<false>(*this);
    }

    /**
     * @brief Gives an iterator to the first part of a const one.
     *
     * @return the iterator.
     */
    template<typename Base = const View,
             typename enable_if<
                 ( (re_std::internal::is_forward_range<View>::value)  &&
                   (re_std::internal::is_forward_range<Base>::value)  &&
                   (re_std::internal::is_forward_range<
                        const Pattern>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    outer_iterator<is_const<Base>::value>
    begin() const
    {
        return outer_iterator<true>(*this, ranges::begin(m_base));
    }

    /**
     * @brief Gives the end, as an iterator, where the view has one.
     *
     * @return an iterator.
     */
    template<typename Base = View,
             typename enable_if<
                 ( (re_std::internal::is_forward_range<Base>::value) &&
                   (re_std::internal::is_common_range<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    outer_iterator<( (re_std::internal::is_simple_view<Base>::value) &&
                     (re_std::internal::is_simple_view<Pattern>::value) )>
    end()
    {
        return outer_iterator<( (
            re_std::internal::is_simple_view<Base>::value) &&
                                (re_std::internal::is_simple_view<
                                    Pattern>::value) )>(
            *this, ranges::end(m_base));
    }

    /**
     * @brief Gives the end of a const one, as an iterator, where the view has
     *        one.
     *
     * @return an iterator.
     */
    template<typename Base = const View,
             typename enable_if<
                 ( (re_std::internal::is_forward_range<View>::value)  &&
                   (re_std::internal::is_forward_range<Base>::value)  &&
                   (re_std::internal::is_forward_range<
                        const Pattern>::value)                        &&
                   (re_std::internal::is_common_range<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    outer_iterator<is_const<Base>::value>
    end() const
    {
        return outer_iterator<true>(*this, ranges::end(m_base));
    }

    /**
     * @brief Gives the end, where the view has no iterator for it.
     *
     * @return what is reached there.
     */
    template<typename Base = const View,
             typename enable_if<
                 !( (re_std::internal::is_forward_range<View>::value)  &&
                   (re_std::internal::is_forward_range<Base>::value)   &&
                   (re_std::internal::is_forward_range<
                        const Pattern>::value)                         &&
                   (re_std::internal::is_common_range<Base>::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    default_sentinel_t
    end() const
    {
        return default_sentinel_t();
    }

private:
    // current_cache
    //   type: room for the iterator over what is read once; none, where there
    // is no need.
    typedef typename conditional<
        re_std::internal::is_forward_range<View>::value,
        re_std::internal::no_cache,
        re_std::internal::non_propagating_cache<iterator_t<View> > >::type
        current_cache;

    View          m_base;
    Pattern       m_pattern;
    current_cache m_current;
};

// lazy_split_view::outer_iterator
//   class: an iterator over the parts.
template<typename View,
         typename Pattern>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value)     &&
              (re_std::internal::is_view<Pattern>::value)  &&
              (re_std::internal::is_split_lazily<View, Pattern>::value))
#endif
template<bool IsConst>
class lazy_split_view<View, Pattern>::outer_iterator
    : public re_std::internal::category_member<
          re_std::internal::is_forward_range<
              re_std::internal::maybe_const<IsConst, View> >::value,
          re_std::internal::input_category>
{
    // Parent, Base
    //   type: the view, and the view that it is made of, const or not.
    typedef re_std::internal::maybe_const<IsConst, lazy_split_view> Parent;
    typedef re_std::internal::maybe_const<IsConst, View>            Base;

    // is_kept, is_tiny
    //   type: whether the iterator over the elements is in this one, and not in
    // the view, as it is where they are read once; whether the pattern has one
    // element at most.
    typedef re_std::internal::is_forward_range<View>  is_kept;
    typedef re_std::internal::is_tiny_range<Pattern>  is_tiny;

    template<bool>
    friend class outer_iterator;

    friend lazy_split_view;

    template<bool>
    friend class inner_iterator;

public:
    // iterator_concept
    //   type: how it goes.
    typedef typename conditional<
        re_std::internal::is_forward_range<Base>::value,
        re_std::internal::std_forward_tag,
        re_std::internal::std_input_tag>::type iterator_concept;

    // value_type, difference_type, reference, pointer
    //   type: a part, and the distance's between two elements.
    typedef part<IsConst>            value_type;
    typedef range_difference_t<Base> difference_type;
    typedef part<IsConst>            reference;
    typedef void                     pointer;

    /**
     * @brief Makes one of nothing.
     */
    RE_STD_CONSTEXPR
    outer_iterator() noexcept(
        is_nothrow_default_constructible<
            own_current>::value)
        : m_parent(nullptr),
          m_current(),
          m_ends_empty(false)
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
                   (is_convertible<iterator_t<View>,
                                iterator_t<Base> >::value) ),
                 int>::type = 0>
    RE_STD_CONSTEXPR
    outer_iterator(
        outer_iterator<WasConst> _other
    )
        : m_parent(_other.m_parent),
          m_current(re_std::move(_other.m_current)),
          m_ends_empty(_other.m_ends_empty)
    {}

    /**
     * @brief Gives the part.
     *
     * @return a range of its elements.
     */
    RE_STD_CONSTEXPR
    value_type
    operator*() const
    {
        return value_type(*this);
    }

    /**
     * @brief Goes to the next part.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    outer_iterator&
    operator++()
    {
        const sentinel_t<Base> end = ranges::end(m_parent->m_base);

        if (current(is_kept()) == end)
        {
            m_ends_empty = false;
        }
        else if (ranges::empty(m_parent->m_pattern))
        {
            ++current(is_kept());
        }
        else
        {
            skip_pattern(end, is_tiny());
        }

        return *this;
    }

    /**
     * @brief Goes to the next part.
     *
     * @return one that is where this one was.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_forward_range<Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    outer_iterator
    operator++(
        int
    )
    {
        outer_iterator old(*this);

        ++*this;

        return old;
    }

    /**
     * @brief Goes to the next part, of a range that is read once.
     */
    template<typename Held = Base,
             typename enable_if<
                 !re_std::internal::is_forward_range<Held>::value,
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
     * @brief Says whether two iterators are at the same element.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if they are.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_forward_range<Held>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const outer_iterator& _a,
        const outer_iterator& _b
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
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_forward_range<Held>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator!=(
        const outer_iterator& _a,
        const outer_iterator& _b
    )
    {
        return !(_a == _b);
    }

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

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
        const outer_iterator& _a,
        const default_sentinel_t&
    )
    {
        return ( (static_cast<bool>(_a.current(is_kept()) ==
                                    ranges::end(_a.m_parent->m_base))) &&
                 (!_a.m_ends_empty) );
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
        const default_sentinel_t& _a,
        const outer_iterator&     _b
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
        const outer_iterator&     _a,
        const default_sentinel_t& _b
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
        const default_sentinel_t& _a,
        const outer_iterator&     _b
    )
    {
        return !(_b == _a);
    }

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

private:
    /**
     * @brief Makes one of a view that has the iterator over the elements
     *        itself.
     *
     * @param[in,out] _parent  the view.
     */
    RE_STD_CONSTEXPR explicit
    outer_iterator(
        Parent& _parent
    )
        : m_parent(re_std::addressof(_parent)),
          m_current(),
          m_ends_empty(false)
    {}

    /**
     * @brief Makes one of a view and where a part begins.
     *
     * @param[in,out] _parent   the view.
     * @param[in]     _current  where.
     */
    RE_STD_CONSTEXPR
    outer_iterator(
        Parent&          _parent,
        iterator_t<Base> _current
    )
        : m_parent(re_std::addressof(_parent)),
          m_current(re_std::move(_current)),
          m_ends_empty(false)
    {}

    // no_current
    //   struct: what is in the place of the iterator over the elements, where
    // the view has it.
    struct no_current
    {};

    /**
     * @brief Gives the iterator over the elements: this one's.
     *
     * @return a reference to it.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    iterator_t<Base>&
    current(
        true_type
    )
    {
        return m_current;
    }

    /**
     * @brief Gives the iterator over the elements: the view's.
     *
     * @return a reference to it.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    iterator_t<Base>&
    current(
        false_type
    )
    {
        return *m_parent->m_current;
    }

    /**
     * @brief The same, of a const one.
     *
     * @return a reference to it.
     */
    template<typename = void>
    RE_STD_CONSTEXPR
    const iterator_t<Base>&
    current(
        true_type
    ) const
    {
        return m_current;
    }

    /**
     * @brief The same, of a const one.
     *
     * @return a reference to it.
     */
    template<typename = void>
    RE_STD_CONSTEXPR
    const iterator_t<Base>&
    current(
        false_type
    ) const
    {
        return *m_parent->m_current;
    }

    /**
     * @brief Goes past the next pattern of one element.
     *
     * @param[in] _end  the end of the elements.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    void
    skip_pattern(
        const sentinel_t<Base>& _end,
        true_type
    )
    {
        iterator_t<Base>& at = current(is_kept());

        for (; at != _end; ++at)
        {
            if (static_cast<bool>(*at == *ranges::begin(m_parent->m_pattern)))
            {
                ++at;
                m_ends_empty = static_cast<bool>(at == _end);

                return;
            }
        }

        return;
    }

    /**
     * @brief Goes past the next pattern of more than one.
     *
     * @param[in] _end  the end of the elements.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    void
    skip_pattern(
        const sentinel_t<Base>& _end,
        false_type
    )
    {
        iterator_t<Base>& at = current(is_kept());

        do
        {
            iterator_t<Base> here  = at;
            auto             other = ranges::begin(m_parent->m_pattern);

            while ( (here != _end)                               &&
                    (other != ranges::end(m_parent->m_pattern))  &&
                    (static_cast<bool>(*here == *other)) )
            {
                ++here;
                ++other;
            }

            if (other == ranges::end(m_parent->m_pattern))
            {
                at           = here;
                m_ends_empty = static_cast<bool>(at == _end);

                return;
            }

            ++at;
        }
        while (at != _end);

        return;
    }

    // own_current
    //   type: the iterator over the elements, or nothing.
    typedef typename conditional<is_kept::value,
                                 iterator_t<Base>,
                                 no_current>::type own_current;

    Parent*     m_parent;
    own_current m_current;
    bool        m_ends_empty;
};

// lazy_split_view::part
//   class: the elements before the next pattern.
template<typename View,
         typename Pattern>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value)     &&
              (re_std::internal::is_view<Pattern>::value)  &&
              (re_std::internal::is_split_lazily<View, Pattern>::value))
#endif
template<bool IsConst>
class lazy_split_view<View, Pattern>::part
    : public view_interface<
          typename lazy_split_view<View, Pattern>::template part<IsConst> >
{
    template<bool>
    friend class outer_iterator;

public:
    /**
     * @brief Gives an iterator to its first element.
     *
     * @return the iterator.
     */
    RE_STD_CONSTEXPR
    inner_iterator<IsConst>
    begin() const
    {
        return inner_iterator<IsConst>(m_at);
    }

    /**
     * @brief Gives its end: where the pattern is.
     *
     * @return what is reached there.
     */
    RE_STD_CONSTEXPR
    default_sentinel_t
    end() const RE_STD_NOEXCEPT
    {
        return default_sentinel_t();
    }

private:
    /**
     * @brief Makes one of where it begins.
     *
     * @param[in] _at  an iterator over the parts.
     */
    RE_STD_CONSTEXPR explicit
    part(
        outer_iterator<IsConst> _at
    )
        : m_at(re_std::move(_at))
    {}

    outer_iterator<IsConst> m_at;
};

// lazy_split_view::inner_iterator
//   class: an iterator over the elements of a part.
template<typename View,
         typename Pattern>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_view<View>::value)     &&
              (re_std::internal::is_view<Pattern>::value)  &&
              (re_std::internal::is_split_lazily<View, Pattern>::value))
#endif
template<bool IsConst>
class lazy_split_view<View, Pattern>::inner_iterator
    : public re_std::internal::category_member<
          re_std::internal::is_forward_range<
              re_std::internal::maybe_const<IsConst, View> >::value,
          re_std::internal::lazy_part_category<
              re_std::internal::maybe_const<IsConst, View> >>
{
    // Base, is_kept, is_tiny
    //   type: as the iterator's over the parts.
    typedef re_std::internal::maybe_const<IsConst, View> Base;
    typedef re_std::internal::is_forward_range<View>     is_kept;
    typedef re_std::internal::is_tiny_range<Pattern>     is_tiny;

    template<bool>
    friend class inner_iterator;

    friend lazy_split_view;

public:
    // iterator_concept
    //   type: how it goes.
    typedef typename outer_iterator<IsConst>::iterator_concept iterator_concept;

    // value_type, difference_type, reference, pointer
    //   type: the elements', and the distance's between two.
    typedef range_value_t<Base>      value_type;
    typedef range_difference_t<Base> difference_type;
    typedef range_reference_t<Base>  reference;
    typedef void                     pointer;

    /**
     * @brief Makes one of nothing.
     */
    RE_STD_CONSTEXPR
    inner_iterator() noexcept(
        is_nothrow_default_constructible<
            outer_iterator<IsConst> >::value)
        : m_at(),
          m_stepped(false)
    {}

    /**
     * @brief Makes one of where a part begins.
     *
     * @param[in] _at  an iterator over the parts.
     */
    RE_STD_CONSTEXPR explicit
    inner_iterator(
        outer_iterator<IsConst> _at
    )
        : m_at(re_std::move(_at)),
          m_stepped(false)
    {}

    /**
     * @brief Gives the iterator of the view.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    const iterator_t<Base>&
    base() const& RE_STD_NOEXCEPT
    {
        return m_at.current(is_kept());
    }

    /**
     * @brief Gives the iterator of the view, moved.
     *
     * @return the iterator.
     */
    template<typename Held = View,
             typename enable_if<
                 re_std::internal::is_forward_range<Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    iterator_t<Base>
    base() &&
    {
        return re_std::move(m_at.current(is_kept()));
    }

    /**
     * @brief Gives the element.
     *
     * @return what the view's iterator gives.
     */
    RE_STD_CONSTEXPR
    reference
    operator*() const
    {
        return *m_at.current(is_kept());
    }

    /**
     * @brief Goes to the next element.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    inner_iterator&
    operator++()
    {
        m_stepped = true;
        step(steps_on());

        return *this;
    }

    /**
     * @brief Goes to the next element.
     *
     * @return one that is where this one was.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_forward_range<Held>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    inner_iterator
    operator++(
        int
    )
    {
        inner_iterator old(*this);

        ++*this;

        return old;
    }

    /**
     * @brief Goes to the next element, of a range that is read once.
     */
    template<typename Held = Base,
             typename enable_if<
                 !re_std::internal::is_forward_range<Held>::value,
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
     * @brief Says whether two iterators are at the same element.
     *
     * @param[in] _a  the one.
     * @param[in] _b  the other.
     * @return true if they are.
     */
    template<typename Held = Base,
             typename enable_if<
                 re_std::internal::is_forward_range<Held>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const inner_iterator& _a,
        const inner_iterator& _b
    )
    {
        return static_cast<bool>(_a.m_at.m_current == _b.m_at.m_current);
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
                 re_std::internal::is_forward_range<Held>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR
    bool
    operator!=(
        const inner_iterator& _a,
        const inner_iterator& _b
    )
    {
        return !(_a == _b);
    }

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says whether an iterator is at the end.
     *
     * @param[in] _a  the iterator.
     * @param[in] _b  the end.
     * @return true if the pattern is there, or the end of the elements.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const inner_iterator& _a,
        const default_sentinel_t&
    )
    {
        return _a.is_at_pattern(is_tiny());
    }

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says whether an iterator is at the end.
     *
     * @param[in] _a  the end.
     * @param[in] _b  the iterator.
     * @return true if the pattern is there, or the end of the elements.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const default_sentinel_t& _a,
        const inner_iterator&     _b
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
        const inner_iterator&     _a,
        const default_sentinel_t& _b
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
        const default_sentinel_t& _a,
        const inner_iterator&     _b
    )
    {
        return !(_b == _a);
    }

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Gives the element, to be moved from.
     *
     * @param[in] _at  the iterator.
     * @return what the view's own iter_move gives.
     */
    friend RE_STD_CONSTEXPR
    range_rvalue_reference_t<Base>
    iter_move(
        const inner_iterator& _at
    ) noexcept(
        noexcept(ranges::iter_move(
            re_std::declval<const iterator_t<Base>&>())))
    {
        return ranges::iter_move(_at.m_at.current(is_kept()));
    }

    /**
     * @brief Exchanges two elements.
     *
     * @param[in] _a  an iterator to the one.
     * @param[in] _b  an iterator to the other.
     */
    template<typename Held = iterator_t<Base>,
             typename enable_if<
                 re_std::internal::is_indirectly_swappable<Held>::value,
                 int>::type = 0>
    friend RE_STD_CONSTEXPR_CPP14
    void
    iter_swap(
        const inner_iterator& _a,
        const inner_iterator& _b
    ) noexcept(
        noexcept(ranges::iter_swap(
            re_std::declval<const Held&>(),
            re_std::declval<const Held&>())))
    {
        ranges::iter_swap(_a.m_at.current(is_kept()),
                          _b.m_at.current(is_kept()));

        return;
    }

private:
    // steps_on
    //   type: whether ++ goes to another element: not where one is read once
    // and the pattern is empty, for each part has one, and ++ of the other goes
    // on.
    typedef integral_constant<
        bool,
        ( (is_kept::value) ||
          (!re_std::internal::is_empty_pattern<Pattern>::value) )> steps_on;

    /**
     * @brief Goes to the next element.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    void
    step(
        true_type
    )
    {
        ++m_at.current(is_kept());

        return;
    }

    /**
     * @brief Stays.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    void
    step(
        false_type
    )
    {
        return;
    }

    /**
     * @brief Says whether a pattern of one element at most is here, or the end.
     *
     * @return true if it is.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    bool
    is_at_pattern(
        true_type
    ) const
    {
        const iterator_t<Base>& at = m_at.current(is_kept());

        if (at == ranges::end(m_at.m_parent->m_base))
        {
            return true;
        }

        if (ranges::empty(m_at.m_parent->m_pattern))
        {
            return m_stepped;
        }

        return static_cast<bool>(
            *at == *ranges::begin(m_at.m_parent->m_pattern));
    }

    /**
     * @brief Says whether a pattern is here, or the end.
     *
     * @return true if it is.
     */
    template<typename = void>
    RE_STD_CONSTEXPR_CPP14
    bool
    is_at_pattern(
        false_type
    ) const
    {
        iterator_t<Base> at    = m_at.current(is_kept());
        auto             other = ranges::begin(m_at.m_parent->m_pattern);

        if (at == ranges::end(m_at.m_parent->m_base))
        {
            return true;
        }

        if (other == ranges::end(m_at.m_parent->m_pattern))
        {
            return m_stepped;
        }

        do
        {
            if (!static_cast<bool>(*at == *other))
            {
                return false;
            }

            ++other;

            if (other == ranges::end(m_at.m_parent->m_pattern))
            {
                return true;
            }

            ++at;
        }
        while (at != ranges::end(m_at.m_parent->m_base));

        return false;
    }

    outer_iterator<IsConst> m_at;
    bool                    m_stepped;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Range,
         typename Pattern>
lazy_split_view(
    Range&&,
    Pattern&&
) -> lazy_split_view<views::all_t<Range>, views::all_t<Pattern> >;

template<typename Range>
lazy_split_view(
    Range&&,
    range_value_t<Range>
) -> lazy_split_view<views::all_t<Range>,
                     single_view<range_value_t<Range> > >;

#endif

}  // ranges

using ranges::lazy_split_view;

namespace internal
{

    // lazy_split_made
    //   trait: what views::lazy_split makes of a Range and what is Given with
    // it: nothing here.
    template<typename Range,
             typename Given,
             int      Way>
    struct lazy_split_made
    {};

    // lazy_split_made<Range, Given, 1>
    //   trait: a view of the range and of the pattern.
    template<typename Range,
             typename Given>
    struct lazy_split_made<Range, Given, 1>
        : type_identity<ranges::lazy_split_view<ranges::views::all_t<Range>,
                                               ranges::views::all_t<Given> > >
    {};

    // lazy_split_made<Range, Given, 2>
    //   trait: a view of the range, and of the one element that is given.
    template<typename Range,
             typename Given>
    struct lazy_split_made<Range, Given, 2>
        : type_identity<ranges::lazy_split_view<
              ranges::views::all_t<Range>,
              ranges::single_view<ranges::range_value_t<Range> > > >
    {};

    // is_lazy_split_pattern
    //   trait: whether what is Given is itself a pattern for a Range.
    template<typename Range,
             typename Given,
             bool     IsRange = ( (is_viewable_range<Range>::value) &&
                                  (is_viewable_range<Given>::value) )>
    struct is_lazy_split_pattern
        : false_type
    {};

    // is_lazy_split_pattern<Range, Given, true>
    //   trait: asks.
    template<typename Range,
             typename Given>
    struct is_lazy_split_pattern<Range, Given, true>
        : is_split_lazily<ranges::views::all_t<Range>,
                         ranges::views::all_t<Given> >
    {};

    // is_lazy_split_element
    //   trait: whether what is Given becomes an element of a Range.
    template<typename Range,
             typename Given,
             bool     IsRange = ( (is_viewable_range<Range>::value) &&
                                  (is_input_range<Range>::value) )>
    struct is_lazy_split_element
        : false_type
    {};

    // is_lazy_split_element<Range, Given, true>
    //   trait: asks.
    template<typename Range,
             typename Given>
    struct is_lazy_split_element<Range, Given, true>
        : is_convertible<Given,
                         ranges::range_value_t<Range> >
    {};

    // lazy_split_way
    //   trait: which of the two views it is: 1 of a pattern, 2 of an element, 0
    // none.
    template<typename Range,
             typename Given>
    struct lazy_split_way
        : integral_constant<
              int,
              ( is_lazy_split_pattern<Range, Given>::value
                ? 1
                : ( is_lazy_split_element<Range, Given>::value ? 2 : 0 ) )>
    {};

    // lazy_split_fn
    //   struct: views::lazy_split.
    struct lazy_split_fn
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
        typename lazy_split_made<Range,
                                Given,
                                lazy_split_way<Range, Given>::value>::type
        operator()(
            Range&& _range,
            Given&& _between
        ) const
        {
            return of(re_std::forward<Range>(_range),
                      re_std::forward<Given>(_between),
                      integral_constant<int,
                                        lazy_split_way<Range, Given>::value>());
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
        adaptor_bound_to<lazy_split_fn, Given>
        operator()(
            Given&& _between
        ) const
        {
            return adaptor_bound_to<lazy_split_fn, Given>(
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
        typename lazy_split_made<Range, Given, 1>::type
        of(
            Range&& _range,
            Given&& _between,
            integral_constant<int, 1>
        )
        {
            return typename lazy_split_made<Range, Given, 1>::type(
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
        typename lazy_split_made<Range, Given, 2>::type
        of(
            Range&& _range,
            Given&& _between,
            integral_constant<int, 2>
        )
        {
            return typename lazy_split_made<Range, Given, 2>::type(
                re_std::forward<Range>(_range),
                re_std::forward<Given>(_between));
        }
    };

}  // internal

namespace ranges
{

namespace views
{

    // lazy_split
    //   object: makes a view of the parts of a range that a pattern is between,
    // each found as it is gone through.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::lazy_split_fn lazy_split{};

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_LAZY_SPLIT_VIEW_HPP
