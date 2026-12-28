/*******************************************************************************
* djinterp [re_std]                                       basic_istream_view.hpp
*
* basic_istream_view, istream_view and wistream_view, and views::istream:
*   What is read from a stream of std's, one value after the other, as a range.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::istream_view and
* re_std::views::istream, part of re_std's <ranges>; it needs C++11 or later.
* The program brings std's <istream>, which is only named here:
*
*     for (int i : re_std::views::istream<int>(std::cin)) { ... }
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
* path:      /inc/re_std/cpp/ranges/basic_istream_view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_BASIC_ISTREAM_VIEW_HPP
#define RE_STD_RANGES_BASIC_ISTREAM_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // ptrdiff_t
#include <iosfwd>   // basic_istream, char_traits
// re_std
#include "../concepts/concept_traits.hpp"     // is_movable
#include "../iterator/default_sentinel.hpp"   // default_sentinel_t
#include "../iterator/std_iterator_tags.hpp"  // the tags that std knows
#include "../memory/addressof.hpp"            // addressof
#include "../type_traits/type_traits.hpp"     // conditional, enable_if, is_...
#include "../utility/declval.hpp"             // declval
#include "./view_interface.hpp"               // view_interface
#include "./view_iterator_tags.hpp"           // the tags of a view's iterators


namespace re_std
{

namespace internal
{

    // istream_view_category
    //   type: has the member iterator_category below C++20, where nothing is an
    // iterator without; from C++20 on it has none, as std says.
    typedef category_member<false, input_category> istream_view_category;

    // reads_from
    //   trait: whether a Type is read from a stream of CharT by >>.
    template<typename Type,
             typename CharT,
             typename Traits,
             typename = void>
    struct reads_from
        : false_type
    {};

    // reads_from<Type, CharT, Traits, void_t<...>>
    //   trait: true, where it is.
    template<typename Type,
             typename CharT,
             typename Traits>
    struct reads_from<
        Type,
        CharT,
        Traits,
        void_t<decltype(re_std::declval<std::basic_istream<CharT, Traits>&>() >>
                        re_std::declval<Type&>())> >
        : true_type
    {};

}  // internal

namespace ranges
{

// basic_istream_view
//   class: what is read from a stream of std's, one Type after the other, until
// there is none.
template<typename Type,
         typename CharT,
         typename Traits = std::char_traits<CharT>>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_movable<Type>::value)  &&
              (is_default_constructible<Type>::value)      &&
              (re_std::internal::reads_from<Type,
                                            CharT,
                                            Traits>::value))
#endif
class basic_istream_view
    : public view_interface<basic_istream_view<Type, CharT, Traits> >
{
    static_assert( ( (re_std::internal::is_movable<Type>::value) &&
                     (is_default_constructible<Type>::value) ),
        "re_std::ranges::basic_istream_view: its values are made of nothing, "
        "and moved");

    class iterator;

public:
    /**
     * @brief Makes one of a stream.
     *
     * @param[in,out] _stream  the stream, which has to outlive it.
     */
    RE_STD_CONSTEXPR explicit
    basic_istream_view(
        std::basic_istream<CharT, Traits>& _stream
    )
        : m_stream(re_std::addressof(_stream)),
          m_value()
    {}

    /**
     * @brief Reads the first value.
     *
     * @return an iterator to it.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator
    begin()
    {
        *m_stream >> m_value;

        return iterator(*this);
    }

    /**
     * @brief Gives the end: where the stream has nothing more.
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
    std::basic_istream<CharT, Traits>* m_stream;
    Type                               m_value;
};

// basic_istream_view::iterator
//   class: reads the next value where it goes on: not to be copied.
template<typename Type,
         typename CharT,
         typename Traits>
#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    requires ((re_std::internal::is_movable<Type>::value)  &&
              (is_default_constructible<Type>::value)      &&
              (re_std::internal::reads_from<Type,
                                            CharT,
                                            Traits>::value))
#endif
class basic_istream_view<Type, CharT, Traits>::iterator
    : public re_std::internal::istream_view_category
{

    friend basic_istream_view;

public:
    // iterator_concept, value_type, difference_type, reference, pointer
    //   type: it is read once; what is read, and a distance that there is none
    // of.
    typedef re_std::internal::std_input_tag iterator_concept;
    typedef Type           value_type;
    typedef std::ptrdiff_t difference_type;
    typedef Type&          reference;
    typedef Type*          pointer;

    // one that is copied would read for both
    iterator(const iterator&) = delete;
    iterator(iterator&&)      = default;

    iterator& operator=(const iterator&) = delete;
    iterator& operator=(iterator&&)      = default;

    /**
     * @brief Reads the next value.
     *
     * @return *this.
     */
    RE_STD_CONSTEXPR_CPP14
    iterator&
    operator++()
    {
        *m_parent->m_stream >> m_parent->m_value;

        return *this;
    }

    /**
     * @brief Reads the next value.
     */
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
     * @brief Gives the value that was read.
     *
     * @return a reference to it, in the view.
     */
    RE_STD_CONSTEXPR
    Type&
    operator*() const
    {
        return m_parent->m_value;
    }

    /**
     * @brief Says whether an iterator is at the end.
     *
     * @param[in] _a  the iterator.
     * @param[in] _b  the end.
     * @return true if the stream had nothing more.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const iterator& _a,
        const default_sentinel_t&
    )
    {
        return !(*_a.m_parent->m_stream);
    }

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Says whether an iterator is at the end.
     *
     * @param[in] _a  the end.
     * @param[in] _b  the iterator.
     * @return true if the stream had nothing more.
     */
    friend RE_STD_CONSTEXPR
    bool
    operator==(
        const default_sentinel_t& _a,
        const iterator&           _b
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
        const iterator&           _a,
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
        const iterator&           _b
    )
    {
        return !(_b == _a);
    }

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

private:
    /**
     * @brief Makes one of the view, whose value was read.
     *
     * @param[in] _parent  the view.
     */
    RE_STD_CONSTEXPR explicit
    iterator(
        basic_istream_view& _parent
    ) RE_STD_NOEXCEPT
        : m_parent(re_std::addressof(_parent))
    {}

    basic_istream_view* m_parent;
};

// istream_view, wistream_view
//   type: that of a stream of char, and of wchar_t.
template<typename Type>
using istream_view = basic_istream_view<Type, char>;

template<typename Type>
using wistream_view = basic_istream_view<Type, wchar_t>;

}  // ranges

using ranges::basic_istream_view;
using ranges::istream_view;
using ranges::wistream_view;

namespace internal
{

    // istream_fn
    //   struct: views::istream of a Type.
    template<typename Type>
    struct istream_fn
    {
        /**
         * @brief Makes a view of what is read from a stream.
         *
         * @param[in,out] _stream  the stream, which has to outlive the view.
         * @return the view.
         */
        template<typename CharT,
                 typename Traits,
                 typename enable_if<reads_from<Type, CharT, Traits>::value,
                                    int>::type = 0>
        RE_STD_CONSTEXPR
        ranges::basic_istream_view<Type, CharT, Traits>
        operator()(
            std::basic_istream<CharT, Traits>& _stream
        ) const
        {
            return ranges::basic_istream_view<Type, CharT, Traits>(_stream);
        }
    };

}  // internal

namespace ranges
{

namespace views
{

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    // istream
    //   object: makes a view of what is read from a stream as a Type.
    template<typename Type>
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR re_std::internal::istream_fn<Type> istream{};

#else

    /**
     * @brief Makes a view of what is read from a stream as a Type: an object
     *        from C++14 on, and a function here.
     *
     * @param[in,out] _stream  the stream, which has to outlive the view.
     * @return the view.
     */
    template<typename Type,
             typename CharT,
             typename Traits,
             typename enable_if<
                 re_std::internal::reads_from<Type, CharT, Traits>::value,
                 int>::type = 0>
    RE_STD_CONSTEXPR_INLINE
    ranges::basic_istream_view<Type, CharT, Traits>
    istream(
        std::basic_istream<CharT, Traits>& _stream
    )
    {
        return ranges::basic_istream_view<Type, CharT, Traits>(_stream);
    }

#endif  // RE_STD_LANG_HAS_VARIABLE_TEMPLATES

}  // views

}  // ranges

namespace views = ranges::views;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_BASIC_ISTREAM_VIEW_HPP
