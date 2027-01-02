/*******************************************************************************
* djinterp [re_std]                                              owning_view.hpp
*
* owning_view:
*   A view that has its range in it, and is moved, not copied: what views::all
* makes of an rvalue that is no view.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::owning_view, part of re_std's
* <ranges>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/owning_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.12
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_OWNING_VIEW_HPP
#define RE_STD_RANGES_OWNING_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../concepts/concept_traits.hpp"  // is_movable
#include "../type_traits/type_traits.hpp"  // enable_if, is_...
#include "../utility/declval.hpp"          // declval
#include "../utility/move.hpp"             // move
#include "./enable_borrowed_range.hpp"     // enable_borrowed_range
#include "./iterator_t.hpp"                // iterator_t
#include "./range_checks.hpp"              // is_range and its kin
#include "./range_traits.hpp"              // is_initializer_list
#include "./ranges_access.hpp"             // ranges::begin, end, size
#include "./sentinel_t.hpp"                // sentinel_t
#include "./view_interface.hpp"            // view_interface


namespace re_std
{

namespace ranges
{

// owning_view
//   class: a view that has its range in it, and is moved with it.
template<typename Range>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_range<Range>::value)    &&
              (re_std::internal::is_movable<Range>::value)  &&
              (!re_std::internal::is_initializer_list<
                   Range>::value))
#endif
class owning_view
    : public view_interface<owning_view<Range> >
{
    static_assert( ( (re_std::internal::is_range<Range>::value)    &&
                     (re_std::internal::is_movable<Range>::value)  &&
                     (!re_std::internal::is_initializer_list<
                          Range>::value) ),
        "re_std::ranges::owning_view<Range>: Range is a range that can be "
        "moved, and no initializer_list");

public:
    owning_view() = default;

    /**
     * @brief Makes one of a range, by moving it.
     *
     * @param[in] _range  the range.
     */
    RE_STD_CONSTEXPR
    owning_view(
        Range&& _range
    ) noexcept(is_nothrow_move_constructible<Range>::value)
        : m_range(re_std::move(_range))
    {}

    owning_view(
        owning_view&&
    ) = default;

    owning_view&
    operator=(
        owning_view&&
    ) = default;

    /**
     * @brief Gives the range.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR_CPP14
    Range&
    base() & RE_STD_NOEXCEPT
    {
        return m_range;
    }

    /**
     * @brief Gives the range of a const one.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    const Range&
    base() const& RE_STD_NOEXCEPT
    {
        return m_range;
    }

    /**
     * @brief Gives the range, to be moved from.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR_CPP14
    Range&&
    base() && RE_STD_NOEXCEPT
    {
        return re_std::move(m_range);
    }

    /**
     * @brief Gives the range of a const one, as an rvalue.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    const Range&&
    base() const&& RE_STD_NOEXCEPT
    {
        return re_std::move(m_range);
    }

    /**
     * @brief Gives an iterator to the first element.
     *
     * @return the iterator.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator_t<Range>
    begin()
    {
        return ranges::begin(m_range);
    }

    /**
     * @brief Gives the end.
     *
     * @return an iterator, or a sentinel for one.
     */
    RE_STD_CONSTEXPR_CPP14
    sentinel_t<Range>
    end()
    {
        return ranges::end(m_range);
    }

    /**
     * @brief Gives an iterator to the first element of a const one.
     *
     * @return the iterator.
     */
    template<typename Base = const Range,
             typename enable_if<re_std::internal::is_range<Base>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    iterator_t<Base>
    begin() const
    {
        return ranges::begin(m_range);
    }

    /**
     * @brief Gives the end of a const one.
     *
     * @return an iterator, or a sentinel for one.
     */
    template<typename Base = const Range,
             typename enable_if<re_std::internal::is_range<Base>::value,
                                int>::type = 0>
    RE_STD_CONSTEXPR
    sentinel_t<Base>
    end() const
    {
        return ranges::end(m_range);
    }

    /**
     * @brief Says whether the range has no element.
     *
     * @return true if it has none.
     */
    template<typename Base = Range,
             typename = decltype(ranges::empty(
                 re_std::declval<Base&>()))>
    RE_STD_CONSTEXPR_CPP14
    bool
    empty()
    {
        return ranges::empty(m_range);
    }

    /**
     * @brief Says whether the range has no element; of a const one.
     *
     * @return true if it has none.
     */
    template<typename Base = const Range,
             typename = decltype(ranges::empty(
                 re_std::declval<Base&>()))>
    RE_STD_CONSTEXPR
    bool
    empty() const
    {
        return ranges::empty(m_range);
    }

    /**
     * @brief Says how many elements the range has.
     *
     * @return how many.
     */
    template<typename Base = Range,
             typename enable_if<
                 re_std::internal::is_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    decltype(ranges::size(re_std::declval<Base&>()))
    size()
    {
        return ranges::size(m_range);
    }

    /**
     * @brief Says how many elements the range has; of a const one.
     *
     * @return how many.
     */
    template<typename Base = const Range,
             typename enable_if<
                 re_std::internal::is_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    decltype(ranges::size(re_std::declval<Base&>()))
    size() const
    {
        return ranges::size(m_range);
    }

    /**
     * @brief Says about how many elements the range has.
     *
     * @return about how many.
     */
    template<typename Base = Range,
             typename enable_if<
                 re_std::internal::is_approximately_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    decltype(ranges::reserve_hint(
        re_std::declval<Base&>()))
    reserve_hint()
    {
        return ranges::reserve_hint(m_range);
    }

    /**
     * @brief Says about how many elements the range has; of a const one.
     *
     * @return about how many.
     */
    template<typename Base = const Range,
             typename enable_if<
                 re_std::internal::is_approximately_sized_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    decltype(ranges::reserve_hint(
        re_std::declval<Base&>()))
    reserve_hint() const
    {
        return ranges::reserve_hint(m_range);
    }

    /**
     * @brief Gives a pointer to elements that are in one piece.
     *
     * @return the pointer.
     */
    template<typename Base = Range,
             typename enable_if<
                 re_std::internal::is_contiguous_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_CPP14
    decltype(ranges::data(re_std::declval<Base&>()))
    data()
    {
        return ranges::data(m_range);
    }

    /**
     * @brief Gives a pointer to elements that are in one piece; of a const one.
     *
     * @return the pointer.
     */
    template<typename Base = const Range,
             typename enable_if<
                 re_std::internal::is_contiguous_range<Base>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    decltype(ranges::data(re_std::declval<Base&>()))
    data() const
    {
        return ranges::data(m_range);
    }

private:
    Range m_range = Range();
};

}  // ranges

using ranges::owning_view;

// enable_borrowed_range<owning_view<Range>>
//   trait: as the range's own.
template<typename Range>
struct enable_borrowed_range<ranges::owning_view<Range> >
    : internal::is_borrowing<Range>
{};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_OWNING_VIEW_HPP
