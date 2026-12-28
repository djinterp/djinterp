/*******************************************************************************
* djinterp [re_std]                                                 ref_view.hpp
*
* ref_view:
*   A view of a range that stays where it is: a pointer to it. What views::all
* makes of an lvalue that is no view.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::ref_view, part of re_std's <ranges>;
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
* path:      /inc/re_std/cpp/ranges/ref_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.11
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_REF_VIEW_HPP
#define RE_STD_RANGES_REF_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../memory/addressof.hpp"         // addressof
#include "../type_traits/type_traits.hpp"  // enable_if, is_...
#include "../utility/declval.hpp"          // declval
#include "../utility/forward.hpp"          // forward
#include "./enable_borrowed_range.hpp"     // enable_borrowed_range
#include "./iterator_t.hpp"                // iterator_t
#include "./range_checks.hpp"              // is_range and its kin
#include "./ranges_access.hpp"             // ranges::begin, end, size
#include "./sentinel_t.hpp"                // sentinel_t
#include "./view_interface.hpp"            // view_interface


namespace re_std
{

namespace internal
{

    // is_referred_range
    //   trait: whether a Given is an lvalue that becomes a Range&, and nothing
    // that is gone at the end of the line.
    template<typename Given,
             typename Range>
    struct is_referred_range
    {
    private:
        // the calls that say so; declared, never defined
        static void take(Range&);
        static void take(Range&&) = delete;

        template<typename Asked,
                 typename = decltype(take(re_std::declval<Asked>()))>
        static true_type test(int);

        template<typename>
        static false_type test(...);

    public:
        // value
        //   constant: whether it is.
        static constexpr bool value =
            ( (is_convertible<Given, Range&>::value) &&
              (decltype(test<Given>(0))::value) );
    };

}  // internal

namespace ranges
{

// ref_view
//   class: a view of a range that stays where it is.
template<typename Range>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_range<Range>::value) &&
              (is_object<Range>::value))
#endif
class ref_view
    : public view_interface<ref_view<Range> >
{
    static_assert( ( (re_std::internal::is_range<Range>::value) &&
                     (is_object<Range>::value) ),
        "re_std::ranges::ref_view<Range>: Range is a range, no reference to "
        "one");

public:
    /**
     * @brief Makes one of a range.
     *
     * @param[in] _range  the range: an lvalue, which is to outlive the view.
     */
    template<typename Given,
             typename enable_if<
                 conjunction<
                     negation<is_same<typename remove_cvref<Given>::type,
                                      ref_view> >,
                     re_std::internal::is_referred_range<Given, Range> >::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR
    ref_view(
        Given&& _range
    ) noexcept(
        noexcept(static_cast<Range&>(
            re_std::declval<Given>())))
        : m_range(re_std::addressof(
              static_cast<Range&>(re_std::forward<Given>(_range))))
    {}

    /**
     * @brief Gives the range.
     *
     * @return a reference to it.
     */
    RE_STD_CONSTEXPR
    Range&
    base() const RE_STD_NOEXCEPT
    {
        return *m_range;
    }

    /**
     * @brief Gives an iterator to the first element.
     *
     * @return the iterator.
     */
    RE_STD_CONSTEXPR
    iterator_t<Range>
    begin() const
    {
        return ranges::begin(*m_range);
    }

    /**
     * @brief Gives the end.
     *
     * @return an iterator, or a sentinel for one.
     */
    RE_STD_CONSTEXPR
    sentinel_t<Range>
    end() const
    {
        return ranges::end(*m_range);
    }

    /**
     * @brief Says whether the range has no element.
     *
     * @return true if it has none.
     */
    template<typename Base = Range,
             typename = decltype(ranges::empty(
                 re_std::declval<Base&>()))>
    RE_STD_CONSTEXPR
    bool
    empty() const
    {
        return ranges::empty(*m_range);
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
    RE_STD_CONSTEXPR
    decltype(ranges::size(re_std::declval<Base&>()))
    size() const
    {
        return ranges::size(*m_range);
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
    RE_STD_CONSTEXPR
    decltype(ranges::reserve_hint(
        re_std::declval<Base&>()))
    reserve_hint() const
    {
        return ranges::reserve_hint(*m_range);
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
    RE_STD_CONSTEXPR
    decltype(ranges::data(re_std::declval<Base&>()))
    data() const
    {
        return ranges::data(*m_range);
    }

private:
    Range* m_range;
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER

template<typename Range>
ref_view(
    Range&
) -> ref_view<Range>;

#endif

}  // ranges

using ranges::ref_view;

// enable_borrowed_range<ref_view<Range>>
//   trait: true: the iterators are the range's.
template<typename Range>
struct enable_borrowed_range<ranges::ref_view<Range> >
    : true_type
{};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_REF_VIEW_HPP
