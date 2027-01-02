/*******************************************************************************
* re_std [ranges]                                                         to.hpp
*
* A container of a range's elements:
*   ranges::to<Container>(range, args...), C++23's, makes a Container of what is
* in the range, and range | ranges::to<Container>(args...) does so at the end of
* a pipe. The args go to the constructor after the elements, as an allocator or
* an order does. The container may be re_std's, std's or a program's own, and so
* may the range.
*
*   IT IS MADE in the first of these ways that the container has:
*     Container(range, args...)
*     Container(from_range, range, args...)
*     Container(first, last, args...), where the range's end is an iterator
*     Container(args...), after which it takes one element after another by
*       emplace_back, push_back, emplace_hint or insert, with room asked for
*       first where the range knows its size
*
*   A RANGE OF RANGES, whose elements do not convert to the container's, has
* each of them go through to first: words split from a line become a vector of
* strings.
*
*   WITHOUT ITS ARGUMENTS, as in ranges::to<re_std::vector>(range), a container
* is deduced. From C++17 on that is done as Container(range, args...) would be,
* or the same with from_range or with two iterators. Below C++17, where no class
* is deduced, it is the container of the range's values, or that of the two
* halves of a pair or of what stands for one, as a tuple of two does, and there
* it takes no args.
*
*   std's from_range IS NOT SEEN, since naming it takes std's <ranges>: a
* container of std's takes the two ends, or one element after another. A type of
* a program's own may take re_std's.
*
*   FROM C++11, where re_std's ranges begin.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::to, part of re_std's <ranges>; the
* container's own header comes from elsewhere.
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
* path:      /include/re_std/cpp/ranges/to.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT A CONTAINER TAKES
    ----------------------
    1.  One element after another
    2.  Room
    3.  The ways
2.  A RANGE OF RANGES
    -----------------
3.  THE MAKING
    ----------
4.  THE DEDUCTION
    -------------
5.  THE CLOSURE
    -----------
6.  TO
    --
*/

#ifndef RE_STD_RANGES_TO_HPP
#define RE_STD_RANGES_TO_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../iterator/input_iterator_tag.hpp"  // input_iterator_tag
#include "../iterator/iter_concept.hpp"        // has_iterator_category
#include "../iterator/iterator_traits.hpp"     // iterator_traits
#include "../iterator/std_iterator_tags.hpp"   // std_input_tag
#include "../tuple/tuple.hpp"                  // tuple
#include "../tuple/tuple_get.hpp"              // get
#include "../type_traits/type_traits.hpp"      // conditional, enable_if,
                                                 // is_constructible, void_t
#include "../utility/declval.hpp"                // declval
#include "../utility/forward.hpp"                // forward
#include "../utility/make_integer_sequence.hpp"  // index_sequence_for
#include "../utility/pair_param.hpp"             // internal::pair_like
#include "./common_range.hpp"                    // common_range
#include "./forward_range.hpp"                   // forward_range
#include "./from_range.hpp"                      // from_range
#include "./input_range.hpp"                     // input_range
#include "./iterator_t.hpp"                      // iterator_t
#include "./range_adaptor_closure.hpp"           // range_adaptor_closure
#include "./range_difference_t.hpp"              // range_difference_t
#include "./range_reference_t.hpp"               // range_reference_t
#include "./range_size_t.hpp"                    // range_size_t
#include "./range_value_t.hpp"                   // range_value_t
#include "./ranges_access.hpp"                   // ranges::begin, end, size
#include "./sentinel_t.hpp"                      // sentinel_t
#include "./sized_range.hpp"                     // sized_range
#include "./view.hpp"                            // view
// std
#include <cstddef>  // size_t


namespace re_std
{
namespace ranges
{


//==============================================================================
// 1.  WHAT A CONTAINER TAKES
//==============================================================================

namespace internal
{

    // 1.1    One element after another
    //--------------------------------------------------------------------------
    /**
     * @brief Puts an element at the end of a container by its emplace_back.
     *        Taken first.
     *
     * @param[in,out] _container  the container.
     * @param[in]     _element    the element.
     */
    template<typename Container,
             typename Element>
    RE_STD_CONSTEXPR_CPP14
    auto to_add(
        Container& _container,
        Element&&  _element,
        priority<3>
    ) -> decltype(static_cast<void>(
             _container.emplace_back(re_std::forward<Element>(_element))))
    {
        _container.emplace_back(re_std::forward<Element>(_element));

        return;
    }

    /**
     * @brief Puts an element at the end of a container by its push_back.
     *
     * @param[in,out] _container  the container.
     * @param[in]     _element    the element.
     */
    template<typename Container,
             typename Element>
    RE_STD_CONSTEXPR_CPP14
    auto to_add(
        Container& _container,
        Element&&  _element,
        priority<2>
    ) -> decltype(static_cast<void>(
             _container.push_back(re_std::forward<Element>(_element))))
    {
        _container.push_back(re_std::forward<Element>(_element));

        return;
    }

    /**
     * @brief Puts an element into a container by its emplace_hint, with its end
     *        for the hint, as a set has it.
     *
     * @param[in,out] _container  the container.
     * @param[in]     _element    the element.
     */
    template<typename Container,
             typename Element>
    RE_STD_CONSTEXPR_CPP14
    auto to_add(
        Container& _container,
        Element&&  _element,
        priority<1>
    ) -> decltype(static_cast<void>(
             _container.emplace_hint(_container.end(),
                                     re_std::forward<Element>(_element))))
    {
        _container.emplace_hint(_container.end(),
                                re_std::forward<Element>(_element));

        return;
    }

    /**
     * @brief Puts an element into a container by its insert, with its end for a
     *        place. Taken last.
     *
     * @param[in,out] _container  the container.
     * @param[in]     _element    the element.
     */
    template<typename Container,
             typename Element>
    RE_STD_CONSTEXPR_CPP14
    auto to_add(
        Container& _container,
        Element&&  _element,
        priority<0>
    ) -> decltype(static_cast<void>(
             _container.insert(_container.end(),
                               re_std::forward<Element>(_element))))
    {
        _container.insert(_container.end(),
                          re_std::forward<Element>(_element));

        return;
    }

    // to_can_add
    //   trait: whether a container takes one such element after another in one
    // of those ways: false here.
    template<typename Container,
             typename Element,
             typename = void>
    struct to_can_add
        : false_type
    {};

    // to_can_add<Container, Element, void_t<...> >
    //   trait: true.
    template<typename Container,
             typename Element>
    struct to_can_add
    <
        Container,
        Element,
        void_t<decltype(internal::to_add(re_std::declval<Container&>(),
                                         re_std::declval<Element>(),
                                         priority<3>()))>
    >
        : true_type
    {};

    // 1.2    Room
    //--------------------------------------------------------------------------
    // to_can_reserve
    //   trait: whether a container can be asked for room, and counts it in the
    // type of its size: false here.
    template<typename Container,
             typename = void>
    struct to_can_reserve
        : false_type
    {};

    // to_can_reserve<Container, void_t<...> >
    //   trait: true where capacity() and max_size() give that type.
    template<typename Container>
    struct to_can_reserve
    <
        Container,
        void_t
        <
            decltype(re_std::declval<Container&>().reserve(
                re_std::declval<range_size_t<Container>&>())),
            decltype(re_std::declval<Container&>().capacity()),
            decltype(re_std::declval<Container&>().max_size())
        >
    >
        : integral_constant
          <
              bool,
              ( (is_same<decltype(re_std::declval<Container&>().capacity()),
                         range_size_t<Container> >::value) &&
                (is_same<decltype(re_std::declval<Container&>().max_size()),
                         range_size_t<Container> >::value) )
          >
    {};

    /**
     * @brief Asks for room for all the elements that a range has.
     *
     * @param[in,out] _container  the container.
     * @param[in]     _range      the range.
     */
    template<typename Container,
             typename Range>
    RE_STD_CONSTEXPR_CPP14
    void
    to_reserve(
        Container& _container,
        Range&     _range,
        true_type
    )
    {
        _container.reserve(
            static_cast<range_size_t<Container> >(ranges::size(_range)));

        return;
    }

    /**
     * @brief Asks for none, where the range does not know how many it has or
     *        the container has no such thing.
     */
    template<typename Container,
             typename Range>
    RE_STD_CONSTEXPR_CPP14
    void
    to_reserve(
        Container&,
        Range&,
        false_type
    )
    {
        return;
    }

    // 1.3    The ways
    //--------------------------------------------------------------------------
    // to_by_range
    //   struct: a way: Container(range, args...).
    struct to_by_range
    {};

    // to_by_tag
    //   struct: a way: Container(from_range, range, args...).
    struct to_by_tag
    {};

    // to_by_ends
    //   struct: a way: Container(first, last, args...).
    struct to_by_ends
    {};

    // to_by_element
    //   struct: a way: Container(args...), then one element after another.
    struct to_by_element
    {};

    // to_by_parts
    //   struct: a way: each element, a range itself, through to first.
    struct to_by_parts
    {};

    // to_by_nothing
    //   struct: no way.
    struct to_by_nothing
    {};

    // to_has_ends
    //   trait: whether the two ends of a range are iterators as C++17 has them,
    // which is what a constructor from two iterators asks for: false here.
    template<typename Range,
             bool IsCommon = ( (common_range<Range>::value) &&
                               (re_std::internal::has_iterator_category<
                                    iterator_traits<iterator_t<Range> >
                                >::value) )>
    struct to_has_ends
        : false_type
    {};

    // to_has_ends<Range, true>
    //   trait: whether they can be read.
    template<typename Range>
    struct to_has_ends<Range, true>
        : is_base_of<input_iterator_tag,
                     typename iterator_traits<
                         iterator_t<Range> >::iterator_category>
    {};

    // to_ends_make
    //   trait: whether a container is made of the two ends of a range: false
    // here, as they are no such iterators.
    template<bool     HasEnds,
             typename Container,
             typename Range,
             typename... Args>
    struct to_ends_make
        : false_type
    {};

    // to_ends_make<true, Container, Range, Args...>
    //   trait: whether it has the constructor.
    template<typename    Container,
             typename    Range,
             typename... Args>
    struct to_ends_make<true, Container, Range, Args...>
        : is_constructible<Container,
                           iterator_t<Range>,
                           sentinel_t<Range>,
                           Args...>
    {};

    // to_way_element
    //   trait: the last way for a container whose elements are the range's.
    // Each of these is asked only where those before it say no.
    template<typename    Container,
             typename    Range,
             typename... Args>
    struct to_way_element
        : conditional
          <
              ( (is_constructible<Container, Args...>::value) &&
                (to_can_add<Container, range_reference_t<Range> >::value) ),
              to_by_element,
              to_by_nothing
          >::type
    {};

    // to_way_ends
    //   trait: the third way, or the last.
    template<typename    Container,
             typename    Range,
             typename... Args>
    struct to_way_ends
        : conditional
          <
              to_ends_make<to_has_ends<Range>::value,
                           Container,
                           Range,
                           Args...>::value,
              to_by_ends,
              to_way_element<Container, Range, Args...>
          >::type
    {};

    // to_way_tag
    //   trait: the second way, or one after it.
    template<typename    Container,
             typename    Range,
             typename... Args>
    struct to_way_tag
        : conditional
          <
              is_constructible<Container,
                               re_std::from_range_t,
                               Range,
                               Args...>::value,
              to_by_tag,
              to_way_ends<Container, Range, Args...>
          >::type
    {};

    // to_way_range
    //   trait: the first way, or one after it.
    template<typename    Container,
             typename    Range,
             typename... Args>
    struct to_way_range
        : conditional
          <
              is_constructible<Container, Range, Args...>::value,
              to_by_range,
              to_way_tag<Container, Range, Args...>
          >::type
    {};

    // to_way_parts
    //   trait: the way for a container whose elements are not the range's.
    template<typename Range>
    struct to_way_parts
        : conditional
          <
              input_range<range_reference_t<Range> >::value,
              to_by_parts,
              to_by_nothing
          >::type
    {};

    // to_is_alike
    //   trait: whether the elements of a range can be those of a container:
    // true here, for one that has none to be seen.
    template<typename Container,
             typename Range,
             bool     IsRange = input_range<Container>::value>
    struct to_is_alike
        : true_type
    {};

    // to_is_alike<Container, Range, true>
    //   trait: whether they convert.
    template<typename Container,
             typename Range>
    struct to_is_alike<Container, Range, true>
        : is_convertible<range_reference_t<Range>, range_value_t<Container> >
    {};

    // to_way
    //   trait: the way that a container is made of a range: it derives from the
    // struct that stands for it.
    template<typename    Container,
             typename    Range,
             typename... Args>
    struct to_way
        : conditional
          <
              to_is_alike<Container, Range>::value,
              to_way_range<Container, Range, Args...>,
              to_way_parts<Range>
          >::type
    {};

}  // internal


//==============================================================================
// 2.  A RANGE OF RANGES
//==============================================================================

namespace internal
{

    // to_type
    //   struct: makes a container of a known type; see section 3.
    template<typename Container>
    struct to_type;

    // to_part_category
    //   struct: the category of an iterator that gives what it makes: none, for
    // one that goes through a range which can be read once.
    template<bool IsForward>
    struct to_part_category
    {};

    // to_part_category<true>
    //   struct: that of C++17 which such an iterator can have.
    template<>
    struct to_part_category<true>
    {
        // iterator_category
        //   type: std's tag, which std's containers look for.
        typedef re_std::internal::std_input_tag iterator_category;
    };

    // to_part_iterator
    //   class: goes through a range of ranges, and gives each as a Part.
    template<typename Range,
             typename Part>
    class to_part_iterator
        : public to_part_category<forward_range<Range>::value>
    {
    public:
        // iterator_concept
        //   type: what it can do.
        typedef re_std::internal::std_input_tag iterator_concept;

        // value_type
        //   type: what a range is made into.
        typedef Part value_type;

        // difference_type
        //   type: the range's.
        typedef range_difference_t<Range> difference_type;

        // pointer
        //   type: none: a Part is made as it is asked for.
        typedef void pointer;

        // reference
        //   type: the Part itself.
        typedef Part reference;

        /**
         * @brief Makes an iterator that is nowhere.
         */
        to_part_iterator() = default;

        /**
         * @brief Makes the iterator at a place in the range.
         *
         * @param[in] _at  the range's iterator there.
         */
        RE_STD_CONSTEXPR explicit
        to_part_iterator(
            iterator_t<Range> _at
        )
            : m_at(static_cast<iterator_t<Range>&&>(_at))
        {}

        /**
         * @brief Makes a Part of the range that is there.
         *
         * @return the Part.
         */
        RE_STD_CONSTEXPR_CPP14
        Part operator*() const
        {
            return to_type<Part>::make(*m_at);
        }

        /**
         * @brief Goes to the next.
         *
         * @return *this.
         */
        RE_STD_CONSTEXPR_CPP14
        to_part_iterator& operator++()
        {
            ++m_at;

            return *this;
        }

        /**
         * @brief Goes to the next.
         *
         * @return the iterator as it was, where the range can be read again.
         */
        RE_STD_CONSTEXPR_CPP14
        typename conditional<forward_range<Range>::value,
                             to_part_iterator,
                             void>::type
        operator++(
            int
        )
        {
            return m_step(
                integral_constant<bool, forward_range<Range>::value>());
        }

        /**
         * @brief Compares two places.
         *
         * @param[in] _a  one.
         * @param[in] _b  the other.
         * @return true where they are the same.
         */
        friend RE_STD_CONSTEXPR
        bool operator==(
            const to_part_iterator& _a,
            const to_part_iterator& _b
        )
        {
            return (_a.m_at == _b.m_at);
        }

        /**
         * @brief Compares two places.
         *
         * @param[in] _a  one.
         * @param[in] _b  the other.
         * @return true where they are not the same.
         */
        friend RE_STD_CONSTEXPR
        bool operator!=(
            const to_part_iterator& _a,
            const to_part_iterator& _b
        )
        {
            return !(_a == _b);
        }

        /**
         * @brief Counts the ranges between two places, where the range's
         *        iterators do.
         *
         * @param[in] _other  the place to count from.
         * @return the number.
         */
        template<typename Base = Range>
        RE_STD_CONSTEXPR
        auto operator-(
            const to_part_iterator& _other
        ) const -> decltype(re_std::declval<const iterator_t<Base>&>() -
                            re_std::declval<const iterator_t<Base>&>())
        {
            return (m_at - _other.m_at);
        }

        /**
         * @brief Gives the range's iterator.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR
        const iterator_t<Range>& base() const RE_STD_NOEXCEPT
        {
            return m_at;
        }

    private:
        /**
         * @brief Goes to the next.
         *
         * @return the iterator as it was.
         */
        RE_STD_CONSTEXPR_CPP14
        to_part_iterator
        m_step(
            true_type
        )
        {
            to_part_iterator before(*this);
            ++m_at;

            return before;
        }

        /**
         * @brief Goes to the next.
         */
        RE_STD_CONSTEXPR_CPP14
        void
        m_step(
            false_type
        )
        {
            ++m_at;

            return;
        }

        iterator_t<Range> m_at;
    };

    // to_part_end
    //   class: the end of a range of ranges, where that is no iterator.
    template<typename Range,
             typename Part>
    class to_part_end
    {
    public:
        /**
         * @brief Makes an end of nothing.
         */
        to_part_end() = default;

        /**
         * @brief Makes the end of a range.
         *
         * @param[in] _end  the range's.
         */
        RE_STD_CONSTEXPR explicit
        to_part_end(
            sentinel_t<Range> _end
        )
            : m_end(static_cast<sentinel_t<Range>&&>(_end))
        {}

        /**
         * @brief Asks whether an iterator is at the end.
         *
         * @param[in] _at   the iterator.
         * @param[in] _end  the end.
         * @return true where it is.
         */
        friend RE_STD_CONSTEXPR
        bool operator==(
            const to_part_iterator<Range, Part>& _at,
            const to_part_end&                   _end
        )
        {
            return (_at.base() == _end.m_end);
        }

        /**
         * @brief Asks whether an iterator is short of the end.
         *
         * @param[in] _at   the iterator.
         * @param[in] _end  the end.
         * @return true where it is.
         */
        friend RE_STD_CONSTEXPR
        bool operator!=(
            const to_part_iterator<Range, Part>& _at,
            const to_part_end&                   _end
        )
        {
            return !(_at == _end);
        }

        /**
         * @brief Asks whether an iterator is at the end.
         *
         * @param[in] _end  the end.
         * @param[in] _at   the iterator.
         * @return true where it is.
         */
        friend RE_STD_CONSTEXPR
        bool operator==(
            const to_part_end&                   _end,
            const to_part_iterator<Range, Part>& _at
        )
        {
            return (_at == _end);
        }

        /**
         * @brief Asks whether an iterator is short of the end.
         *
         * @param[in] _end  the end.
         * @param[in] _at   the iterator.
         * @return true where it is.
         */
        friend RE_STD_CONSTEXPR
        bool operator!=(
            const to_part_end&                   _end,
            const to_part_iterator<Range, Part>& _at
        )
        {
            return !(_at == _end);
        }

    private:
        sentinel_t<Range> m_end;
    };

    // to_parts
    //   class: a range of ranges, seen as one of Parts.
    template<typename Range,
             typename Part>
    class to_parts
    {
    private:
        // is_common
        //   type: whether the range's end is an iterator.
        typedef integral_constant<bool, common_range<Range>::value> is_common;

        // end_type
        //   type: what end() gives, an iterator where the range's is.
        typedef typename conditional<is_common::value,
                                     to_part_iterator<Range, Part>,
                                     to_part_end<Range, Part> >::type end_type;

    public:
        /**
         * @brief Makes the view of a range.
         *
         * @param[in] _range  the range, which has to outlive it.
         */
        RE_STD_CONSTEXPR explicit
        to_parts(
            Range& _range
        ) RE_STD_NOEXCEPT
            : m_range(&_range)
        {}

        /**
         * @brief Gives the first place.
         *
         * @return an iterator there.
         */
        RE_STD_CONSTEXPR_CPP14
        to_part_iterator<Range, Part> begin() const
        {
            return to_part_iterator<Range, Part>(ranges::begin(*m_range));
        }

        /**
         * @brief Gives the end.
         *
         * @return an iterator, where the range's end is one.
         */
        RE_STD_CONSTEXPR_CPP14
        end_type end() const
        {
            return end_type(ranges::end(*m_range));
        }

        /**
         * @brief Gives the number of ranges, where the range knows it.
         *
         * @return the range's size.
         */
        template<typename Base = Range>
        RE_STD_CONSTEXPR_CPP14
        auto size() const -> decltype(ranges::size(re_std::declval<Base&>()))
        {
            return ranges::size(*m_range);
        }

    private:
        Range* m_range;
    };

}  // internal


//==============================================================================
// 3.  THE MAKING
//==============================================================================

namespace internal
{

    // to_type
    //   struct: makes a container of a known type.
    template<typename Container>
    struct to_type
    {
        static_assert(( (is_class<Container>::value) ||
                        (is_union<Container>::value) ),
                      "ranges::to makes an object of a class.");
        static_assert(( (!is_const<Container>::value) &&
                        (!is_volatile<Container>::value) ),
                      "ranges::to makes an object that is not const or "
                      "volatile.");

        /**
         * @brief Makes the container of a range's elements, in the first way
         *        that it has.
         *
         * @param[in] _range  the range.
         * @param[in] _args   what its constructor is to have besides.
         * @return the container.
         */
        template<typename    Range,
                 typename... Args>
        static RE_STD_CONSTEXPR_CPP14
        typename enable_if<input_range<Range>::value, Container>::type
        make(
            Range&&   _range,
            Args&&... _args
        )
        {
            typedef to_way<Container, Range, Args...> way;

            static_assert(!is_base_of<to_by_nothing, way>::value,
                          "ranges::to finds no way to make this container of "
                          "this range.");

            return m_make(way(),
                          re_std::forward<Range>(_range),
                          re_std::forward<Args>(_args)...);
        }

    private:
        /**
         * @brief Makes the container of the range itself.
         *
         * @param[in] _range  the range.
         * @param[in] _args   the other arguments.
         * @return the container.
         */
        template<typename    Range,
                 typename... Args>
        static RE_STD_CONSTEXPR
        Container
        m_make(
            to_by_range,
            Range&&   _range,
            Args&&... _args
        )
        {
            return Container(re_std::forward<Range>(_range),
                             re_std::forward<Args>(_args)...);
        }

        /**
         * @brief Makes the container of the range behind the tag.
         *
         * @param[in] _range  the range.
         * @param[in] _args   the other arguments.
         * @return the container.
         */
        template<typename    Range,
                 typename... Args>
        static RE_STD_CONSTEXPR
        Container
        m_make(
            to_by_tag,
            Range&&   _range,
            Args&&... _args
        )
        {
            return Container(re_std::from_range,
                             re_std::forward<Range>(_range),
                             re_std::forward<Args>(_args)...);
        }

        /**
         * @brief Makes the container of the two ends of the range.
         *
         * @param[in] _range  the range.
         * @param[in] _args   the other arguments.
         * @return the container.
         */
        template<typename    Range,
                 typename... Args>
        static RE_STD_CONSTEXPR
        Container
        m_make(
            to_by_ends,
            Range&&   _range,
            Args&&... _args
        )
        {
            return Container(ranges::begin(_range),
                             ranges::end(_range),
                             re_std::forward<Args>(_args)...);
        }

        /**
         * @brief Makes a container without elements, and puts one after another
         *        into it.
         *
         * @param[in] _range  the range.
         * @param[in] _args   the arguments of the constructor.
         * @return the container.
         */
        template<typename    Range,
                 typename... Args>
        static RE_STD_CONSTEXPR_CPP14
        Container
        m_make(
            to_by_element,
            Range&&   _range,
            Args&&... _args
        )
        {
            Container  result(re_std::forward<Args>(_args)...);
            auto       at  = ranges::begin(_range);
            const auto end = ranges::end(_range);

            internal::to_reserve(result,
                                 _range,
                                 integral_constant
                                 <
                                     bool,
                                     ( (sized_range<Range>::value) &&
                                       (to_can_reserve<Container>::value) )
                                 >());

            for (; at != end; ++at)
            {
                internal::to_add(result,
                                 *at,
                                 priority<3>());
            }

            return result;
        }

        /**
         * @brief Makes the container of the range's elements, each of them made
         *        into one of its own first.
         *
         * @param[in] _range  the range.
         * @param[in] _args   the other arguments.
         * @return the container.
         */
        template<typename    Range,
                 typename... Args>
        static RE_STD_CONSTEXPR_CPP14
        Container
        m_make(
            to_by_parts,
            Range&&   _range,
            Args&&... _args
        )
        {
            typedef to_parts<typename remove_reference<Range>::type,
                             range_value_t<Container> > parts;

            return make(parts(_range),
                        re_std::forward<Args>(_args)...);
        }
    };

}  // internal


//==============================================================================
// 4.  THE DEDUCTION
//==============================================================================

namespace internal
{

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

    // to_read_iterator
    //   struct: what a class is asked about where it takes two iterators: one
    // that reads the range's elements, never made.
    template<typename Range>
    struct to_read_iterator
    {
        // iterator_category
        //   type: std's tag, which std's guides look for.
        typedef re_std::internal::std_input_tag iterator_category;

        // value_type
        //   type: the range's.
        typedef range_value_t<Range> value_type;

        // difference_type
        //   type: any will do.
        typedef std::ptrdiff_t difference_type;

        // pointer
        //   type: that of an element.
        typedef typename add_pointer<range_reference_t<Range> >::type pointer;

        // reference
        //   type: the range's.
        typedef range_reference_t<Range> reference;

        // what such an iterator has; none is defined
        reference operator*() const;
        pointer operator->() const;
        to_read_iterator& operator++();
        to_read_iterator operator++(
            int
        );
        bool operator==(
            const to_read_iterator&
        ) const;
        bool operator!=(
            const to_read_iterator&
        ) const;
    };

    /**
     * @brief Declared only, for decltype: the class deduced from the range
     *        itself. Taken first.
     *
     * @return the class, by its type alone.
     */
    template<template<typename...> class Container,
             typename                    Range,
             typename...                 Args>
    auto to_deduce(
        priority<2>
    ) -> decltype(Container(re_std::declval<Range>(),
                            re_std::declval<Args>()...));

    /**
     * @brief Declared only, for decltype: the class deduced from the range
     *        behind the tag.
     *
     * @return the class, by its type alone.
     */
    template<template<typename...> class Container,
             typename                    Range,
             typename...                 Args>
    auto to_deduce(
        priority<1>
    ) -> decltype(Container(re_std::from_range,
                            re_std::declval<Range>(),
                            re_std::declval<Args>()...));

    /**
     * @brief Declared only, for decltype: the class deduced from two iterators.
     *        Taken last.
     *
     * @return the class, by its type alone.
     */
    template<template<typename...> class Container,
             typename                    Range,
             typename...                 Args>
    auto to_deduce(
        priority<0>
    ) -> decltype(Container(re_std::declval<to_read_iterator<Range> >(),
                            re_std::declval<to_read_iterator<Range> >(),
                            re_std::declval<Args>()...));

#else

    // to_unpack
    //   trait: the two halves of a pair, without const: none here.
    template<typename Value,
             typename = void>
    struct to_unpack
    {};

    // to_unpack<Value, void_t<...> >
    //   trait: those that it names.
    template<typename Value>
    struct to_unpack
    <
        Value,
        void_t<typename Value::first_type,
               typename Value::second_type>
    >
    {
        // first, second
        //   type: the halves.
        typedef typename remove_cv<typename Value::first_type>::type  first;
        typedef typename remove_cv<typename Value::second_type>::type second;
    };

    // to_unpack<Value, enable_if<pair_like<Value> > >
    //   trait: those of what stands for a pair, as a tuple of two does.
    template<typename Value>
    struct to_unpack
    <
        Value,
        typename enable_if<
            re_std::internal::pair_like<Value>::value>::type
    >
    {
        // first, second
        //   type: the halves.
        typedef typename remove_cv<
            typename re_std::internal::pair_like<Value>::first_type>::type
                first;
        typedef typename remove_cv<
            typename re_std::internal::pair_like<Value>::second_type>::type
                second;
    };

    /**
     * @brief Declared only, for decltype: the container of the range's values.
     *        Taken first.
     *
     * @return the class, by its type alone.
     */
    template<template<typename...> class Container,
             typename                    Range>
    auto to_deduce(
        priority<1>
    ) -> Container<range_value_t<Range> >;

    /**
     * @brief Declared only, for decltype: the container of the two halves of
     *        its values, as a map is.
     *
     * @return the class, by its type alone.
     */
    template<template<typename...> class Container,
             typename                    Range>
    auto to_deduce(
        priority<0>
    ) -> Container<typename to_unpack<range_value_t<Range> >::first,
                   typename to_unpack<range_value_t<Range> >::second>;

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

    // to_deduced
    //   trait: the class that a container's name stands for, given a range and
    // other arguments: nothing here, where there is no range.
    template<bool                        IsRange,
             template<typename...> class Container,
             typename                    Range,
             typename...                 Args>
    struct to_deduced
    {};

    // to_deduced<true, Container, Range, Args...>
    //   trait: what is deduced.
    template<template<typename...> class Container,
             typename                    Range,
             typename...                 Args>
    struct to_deduced<true, Container, Range, Args...>
    {
        // type
        //   type: the class.
        typedef decltype(internal::to_deduce<Container, Range, Args...>(
            priority<2>())) type;
    };

    // to_template
    //   struct: makes a container known by its name alone.
    template<template<typename...> class Container>
    struct to_template
    {
        /**
         * @brief Makes the container of a range's elements.
         *
         * @param[in] _range  the range.
         * @param[in] _args   what its constructor is to have besides.
         * @return the container.
         */
        template<typename    Range,
                 typename... Args>
        static RE_STD_CONSTEXPR_CPP14
        typename to_deduced<input_range<Range>::value,
                            Container,
                            Range,
                            Args...>::type
        make(
            Range&&   _range,
            Args&&... _args
        )
        {
            typedef typename to_deduced<true, Container, Range, Args...>::type
                container;

            return to_type<container>::make(re_std::forward<Range>(_range),
                                            re_std::forward<Args>(_args)...);
        }
    };

}  // internal


//==============================================================================
// 5.  THE CLOSURE
//==============================================================================

namespace internal
{

    // to_closure
    //   class: what stands at the end of a pipe: it keeps the arguments, and
    // makes the container of the range that it is called with.
    template<typename    Maker,
             typename... Args>
    class to_closure
        : public range_adaptor_closure<to_closure<Maker, Args...> >
    {
    private:
        // places
        //   type: the places of the arguments.
        typedef index_sequence_for<Args...> places;

    public:
        /**
         * @brief Makes the closure.
         *
         * @param[in] _args  the arguments to keep.
         */
        template<typename... Given>
        RE_STD_CONSTEXPR explicit
        to_closure(
            priority<0>,
            Given&&... _args
        )
            : m_args(re_std::forward<Given>(_args)...)
        {}

        /**
         * @brief Makes the container of a range's elements.
         *
         * @param[in] _range  the range.
         * @return the container.
         */
        template<typename Range>
        RE_STD_CONSTEXPR_CPP14
        auto operator()(
            Range&& _range
        ) & -> decltype(Maker::make(re_std::declval<Range>(),
                                    re_std::declval<Args&>()...))
        {
            return m_call<decltype(Maker::make(re_std::declval<Range>(),
                                               re_std::declval<Args&>()...))>(
                *this,
                re_std::forward<Range>(_range),
                places());
        }

        /**
         * @brief Makes the container of a range's elements.
         *
         * @param[in] _range  the range.
         * @return the container.
         */
        template<typename Range>
        RE_STD_CONSTEXPR_CPP14
        auto operator()(
            Range&& _range
        ) const& -> decltype(Maker::make(re_std::declval<Range>(),
                                         re_std::declval<const Args&>()...))
        {
            return m_call<decltype(Maker::make(
                re_std::declval<Range>(),
                re_std::declval<const Args&>()...))>(
                *this,
                re_std::forward<Range>(_range),
                places());
        }

        /**
         * @brief Makes the container of a range's elements, and gives the
         *        arguments up to it.
         *
         * @param[in] _range  the range.
         * @return the container.
         */
        template<typename Range>
        RE_STD_CONSTEXPR_CPP14
        auto operator()(
            Range&& _range
        ) && -> decltype(Maker::make(re_std::declval<Range>(),
                                     re_std::declval<Args>()...))
        {
            return m_call<decltype(Maker::make(re_std::declval<Range>(),
                                               re_std::declval<Args>()...))>(
                static_cast<to_closure&&>(*this),
                re_std::forward<Range>(_range),
                places());
        }

        /**
         * @brief Makes the container of a range's elements.
         *
         * @param[in] _range  the range.
         * @return the container.
         */
        template<typename Range>
        RE_STD_CONSTEXPR_CPP14
        auto operator()(
            Range&& _range
        ) const&& -> decltype(Maker::make(re_std::declval<Range>(),
                                          re_std::declval<const Args>()...))
        {
            return m_call<decltype(Maker::make(
                re_std::declval<Range>(),
                re_std::declval<const Args>()...))>(
                static_cast<const to_closure&&>(*this),
                re_std::forward<Range>(_range),
                places());
        }

    private:
        /**
         * @brief Makes the container, with the arguments as the closure is
         *        given: to be copied, or to be moved.
         *
         * @param[in] _self   the closure.
         * @param[in] _range  the range.
         * @return the container.
         */
        template<typename       Result,
                 typename       Self,
                 typename       Range,
                 std::size_t... Places>
        static RE_STD_CONSTEXPR_CPP14
        Result
        m_call(
            Self&&  _self,
            Range&& _range,
            index_sequence<Places...>
        )
        {
            return Maker::make(
                re_std::forward<Range>(_range),
                re_std::get<Places>(re_std::forward<Self>(_self).m_args)...);
        }

        tuple<Args...> m_args;
    };

}  // internal


//==============================================================================
// 6.  TO
//==============================================================================

/**
 * @brief Makes a container of a range's elements.
 *
 * @param[in] _range  the range.
 * @param[in] _args   what the container's constructor is to have besides.
 * @return the container.
 */
template<typename    Container,
         typename    Range,
         typename... Args>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename enable_if
<
    ( (!view<Container>::value) &&
      (input_range<Range>::value) ),
    Container
>::type
to(
    Range&&   _range,
    Args&&... _args
)
{
    return internal::to_type<Container>::make(re_std::forward<Range>(_range),
                                              re_std::forward<Args>(_args)...);
}

/**
 * @brief Makes a container of a range's elements, its type deduced from them.
 *
 * @param[in] _range  the range.
 * @param[in] _args   what the container's constructor is to have besides; none
 *                    below C++17.
 * @return the container.
 */
template<template<typename...> class Container,
         typename                    Range,
         typename...                 Args>
RE_STD_NODISCARD RE_STD_CONSTEXPR_CPP14
typename internal::to_deduced<input_range<Range>::value,
                              Container,
                              Range,
                              Args...>::type
to(
    Range&&   _range,
    Args&&... _args
)
{
    return internal::to_template<Container>::make(
        re_std::forward<Range>(_range),
        re_std::forward<Args>(_args)...);
}

/**
 * @brief Gives what makes a container at the end of a pipe:
 *        range | to<Container>(args...) is to<Container>(range, args...).
 *
 * @param[in] _args  what the container's constructor is to have besides; they
 *                   are kept as they are given.
 * @return the closure.
 */
template<typename    Container,
         typename... Args>
RE_STD_NODISCARD RE_STD_CONSTEXPR
typename enable_if
<
    !view<Container>::value,
    internal::to_closure<internal::to_type<Container>,
                         typename decay<Args>::type...>
>::type
to(
    Args&&... _args
)
{
    return internal::to_closure<internal::to_type<Container>,
                                typename decay<Args>::type...>(
        internal::priority<0>(),
        re_std::forward<Args>(_args)...);
}

/**
 * @brief Gives what makes a container at the end of a pipe, its type deduced
 *        from the range's elements.
 *
 * @param[in] _args  what the container's constructor is to have besides; they
 *                   are kept as they are given.
 * @return the closure.
 */
template<template<typename...> class Container,
         typename...                 Args>
RE_STD_NODISCARD RE_STD_CONSTEXPR
internal::to_closure<internal::to_template<Container>,
                     typename decay<Args>::type...>
to(
    Args&&... _args
)
{
    return internal::to_closure<internal::to_template<Container>,
                                typename decay<Args>::type...>(
        internal::priority<0>(),
        re_std::forward<Args>(_args)...);
}

}  // ranges
}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_TO_HPP
