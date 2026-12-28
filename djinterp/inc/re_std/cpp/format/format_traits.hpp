/*******************************************************************************
* djinterp [re_std]                                            format_traits.hpp
*
* Which types <format> writes besides its own:
*   ranges, pairs and tuples of what it writes, std's and re_std's alike, known
* by what they have and not by their names; so none of std's containers has to
* be included for it.
*
*   range_format is how a range is written, and format_kind says which of them a
* type has: a map as {key: value}, a set as {element}, and every other as
* [element].
*
* HOW TO USE
* ----------
*   Include this header for re_std::range_format and re_std::format_kind, part
* of re_std's <format>.
*
*   // a range that is written as a string
*   template<>
*   constexpr re_std::range_format re_std::format_kind<rope> =
*       re_std::range_format::string;
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. format_kind is there from C++14 on,
* which has variable templates.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/re_std/cpp/format/format_traits.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: WHERE A RANGE BEGINS AND ENDS
    ---------------------------------------
2.  INTERNAL: WHAT A RANGE IS OF
    ----------------------------
3.  RANGE_FORMAT AND FORMAT_KIND
    ----------------------------
4.  INTERNAL: WHICH FORMATTER A TYPE HAS
    ------------------------------------
*/

#ifndef RE_STD_FORMAT_TRAITS_HPP
#define RE_STD_FORMAT_TRAITS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./format_arg.hpp"                             // format_argument_of
#include "./format_fwd.hpp"                             // formatter
#include "../tuple/tuple.hpp"                           // tuple
#include "../type_traits/conditional.hpp"               // conditional
#include "../type_traits/integral_constant.hpp"         // integral_constant
#include "../type_traits/is_array.hpp"                  // is_array
#include "../type_traits/is_const.hpp"                  // is_const
#include "../type_traits/is_convertible.hpp"            // is_convertible
#include "../type_traits/is_default_constructible.hpp"  // the trait
#include "../type_traits/is_same.hpp"                   // is_same
#include "../type_traits/is_void.hpp"                   // is_void
#include "../type_traits/is_volatile.hpp"               // is_volatile
#include "../type_traits/remove_cvref.hpp"              // remove_cvref
#include "../type_traits/remove_extent.hpp"             // remove_extent
#include "../type_traits/remove_reference.hpp"          // remove_reference
#include "../type_traits/void_t.hpp"                    // void_t
#include "../utility/declval.hpp"                       // declval
#include "../utility/integer_sequence.hpp"              // integer_sequence

// std
#include <cstddef>  // size_t
#include <utility>  // tuple_size


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: WHERE A RANGE BEGINS AND ENDS
//==============================================================================

namespace internal
{

namespace format_adl
{

    // begin, end
    //   function: hide re_std's own, so that a call finds a type's by its
    // arguments alone.
    void begin() = delete;
    void end() = delete;

    /**
     * @brief Finds where a range begins: by its member.
     *
     * @param[in] _range  the range.
     * @return the iterator.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    auto
    find_begin(
        Range& _range,
        int
    ) -> decltype(_range.begin())
    {
        return _range.begin();
    }

    /**
     * @brief Finds where a range begins: in an array.
     *
     * @return the pointer.
     */
    template<typename    Type,
             std::size_t Count>
    RE_STD_CONSTEXPR_CPP20
    Type*
    find_begin(
        Type (&_range)[Count],
        int
    ) noexcept
    {
        return _range;
    }

    /**
     * @brief Finds where a range begins: by a function beside its type.
     *
     * @param[in] _range  the range.
     * @return the iterator.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    auto
    find_begin(
        Range& _range,
        long
    ) -> decltype(begin(_range))
    {
        return begin(_range);
    }

    /**
     * @brief Finds where a range ends: by its member.
     *
     * @param[in] _range  the range.
     * @return the iterator, or the sentinel.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    auto
    find_end(
        Range& _range,
        int
    ) -> decltype(_range.end())
    {
        return _range.end();
    }

    /**
     * @brief Finds where a range ends: in an array.
     *
     * @return the pointer.
     */
    template<typename    Type,
             std::size_t Count>
    RE_STD_CONSTEXPR_CPP20
    Type*
    find_end(
        Type (&_range)[Count],
        int
    ) noexcept
    {
        return _range + Count;
    }

    /**
     * @brief Finds where a range ends: by a function beside its type.
     *
     * @param[in] _range  the range.
     * @return the iterator, or the sentinel.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    auto
    find_end(
        Range& _range,
        long
    ) -> decltype(end(_range))
    {
        return end(_range);
    }

}  // format_adl

    /**
     * @brief Finds where a range begins.
     *
     * @param[in] _range  the range.
     * @return the iterator.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    auto
    format_begin(
        Range& _range
    ) -> decltype(format_adl::find_begin(_range, 0))
    {
        return format_adl::find_begin(_range, 0);
    }

    /**
     * @brief Finds where a range ends.
     *
     * @param[in] _range  the range.
     * @return the iterator, or the sentinel.
     */
    template<typename Range>
    RE_STD_CONSTEXPR_CPP20
    auto
    format_end(
        Range& _range
    ) -> decltype(format_adl::find_end(_range, 0))
    {
        return format_adl::find_end(_range, 0);
    }

}  // internal


//==============================================================================
// 2.  INTERNAL: WHAT A RANGE IS OF
//==============================================================================

namespace internal
{

    // format_is_of_bool
    //   trait: whether a range says that its values are bool, as
    // std::vector<bool> does, whatever its iterators give: false.
    template<typename Range,
             typename = void>
    struct format_is_of_bool
        : false_type
    {
    };

    // format_is_of_bool<Range, ...>
    //   trait: whether its value_type is.
    template<typename Range>
    struct format_is_of_bool<Range, void_t<typename Range::value_type> >
        : is_same<typename Range::value_type, bool>
    {
    };

    // format_range_of
    //   trait: the elements of a Range, const or not as it stands here; none
    // for what is no range.
    template<typename Range,
             typename = void>
    struct format_range_of
        : false_type
    {
    };

    // format_range_of<Range, ...>
    //   trait: they.
    template<typename Range>
    struct format_range_of
    <
        Range,
        void_t<decltype(*internal::format_begin(re_std::declval<Range&>())),
               decltype(static_cast<bool>(
                   internal::format_begin(re_std::declval<Range&>()) !=
                   internal::format_end(re_std::declval<Range&>())))>
    >
        : true_type
    {
        // reference
        //   type: what an iterator gives.
        typedef decltype(*internal::format_begin(
            re_std::declval<Range&>())) reference;

        // written
        //   type: what is written of it: it, or the bool it stands for.
        typedef typename conditional
        <
            format_is_of_bool<Range>::value,
            bool,
            typename remove_reference<reference>::type
        >::type written;

        // type
        //   type: the element.
        typedef typename remove_cvref<written>::type type;
    };

    // format_pair_of
    //   trait: whether Type is a pair, std's or re_std's or one like them: a
    // class made of two types, first_type and second_type.
    template<typename Type,
             typename = void>
    struct format_pair_of
        : false_type
    {
    };

    // format_pair_of<Pair<First, Second>, ...>
    //   trait: whether it is one.
    template<template<typename, typename> class Pair,
             typename First,
             typename Second>
    struct format_pair_of
    <
        Pair<First, Second>,
        void_t<decltype(re_std::declval<Pair<First, Second>&>().first),
               decltype(re_std::declval<Pair<First, Second>&>().second)>
    >
        : integral_constant
          <
              bool,
              (is_same<typename Pair<First, Second>::first_type,
                       First>::value)                         &&
              (is_same<typename Pair<First, Second>::second_type,
                       Second>::value)
          >
    {
    };

    // format_std_tuple
    //   trait: whether Type is made of types, as many as std's tuple_size says
    // it has elements: false.
    template<typename Type,
             typename = void>
    struct format_std_tuple
        : false_type
    {
    };

    // format_std_tuple<Tuple<Types...>, ...>
    //   trait: whether it is.
    template<template<typename...> class Tuple,
             typename...                 Types>
    struct format_std_tuple
    <
        Tuple<Types...>,
        void_t<decltype(std::tuple_size<Tuple<Types...> >::value)>
    >
        : integral_constant
          <
              bool,
              std::tuple_size<Tuple<Types...> >::value == sizeof...(Types)
          >
    {
    };

    // format_tuple_of
    //   trait: whether Type is a tuple: std's.
    template<typename Type>
    struct format_tuple_of
        : format_std_tuple<Type>
    {
    };

    // format_tuple_of<tuple<Types...>>
    //   trait: true, for re_std's.
    template<typename... Types>
    struct format_tuple_of<tuple<Types...> >
        : true_type
    {
    };

    // format_is_couple
    //   trait: whether Type is a pair, or a tuple of two.
    template<typename Type>
    struct format_is_couple
        : format_pair_of<Type>
    {
    };

    // format_is_couple<Tuple<First, Second>>
    //   trait: whether it is one of them.
    template<template<typename...> class Tuple,
             typename First,
             typename Second>
    struct format_is_couple<Tuple<First, Second> >
        : integral_constant
          <
              bool,
              (format_pair_of<Tuple<First, Second> >::value)  ||
              (format_tuple_of<Tuple<First, Second> >::value)
          >
    {
    };

    // format_is_bool_reference
    //   trait: whether Type stands for a bool elsewhere, as
    // std::vector<bool>::reference does: it is one, and flips it.
    template<typename Type,
             typename = void>
    struct format_is_bool_reference
        : false_type
    {
    };

    // format_is_bool_reference<Type, ...>
    //   trait: whether it is a bool too.
    template<typename Type>
    struct format_is_bool_reference
    <
        Type,
        void_t<decltype(re_std::declval<Type&>().flip())>
    >
        : is_convertible<const Type&, bool>
    {
    };

}  // internal


//==============================================================================
// 3.  RANGE_FORMAT AND FORMAT_KIND
//==============================================================================

#if defined(__GNUC__) && !defined(__clang__)
    // GCC takes the enumerator string for one that hides re_std::string, as
    // one of an enum with no scope would
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wshadow"
#endif

// range_format
//   enum: how a range is written.
enum class range_format
{
    disabled,      // not at all
    map,           // {key: value, key: value}
    set,           // {element, element}
    sequence,      // [element, element]
    string,        // as the string its characters are
    debug_string   // as that string between quotes
};

#if defined(__GNUC__) && !defined(__clang__)
    #pragma GCC diagnostic pop
#endif

template<typename Type>
class optional;  // in <optional>

namespace internal
{

    // format_is_keyed
    //   trait: whether a range has a key_type: false.
    template<typename Range,
             typename = void>
    struct format_is_keyed
        : false_type
    {
    };

    // format_is_keyed<Range, ...>
    //   trait: true.
    template<typename Range>
    struct format_is_keyed<Range, void_t<typename Range::key_type> >
        : true_type
    {
    };

    // format_is_mapped
    //   trait: whether a range has a mapped_type: false.
    template<typename Range,
             typename = void>
    struct format_is_mapped
        : false_type
    {
    };

    // format_is_mapped<Range, ...>
    //   trait: true.
    template<typename Range>
    struct format_is_mapped<Range, void_t<typename Range::mapped_type> >
        : true_type
    {
    };

    // format_kind_of
    //   trait: how a range is written, if a program does not say. One whose
    // elements are of its own type, as a path's are, is not.
    template<typename Range>
    struct format_kind_of
        : integral_constant
          <
              range_format,
              (is_same<typename format_range_of<Range>::type, Range>::value)
                  ? range_format::disabled :
              (!format_is_keyed<Range>::value)
                  ? range_format::sequence :
              ( (format_is_mapped<Range>::value) &&
                (format_is_couple<
                     typename format_range_of<Range>::type>::value) )
                  ? range_format::map
                  : range_format::set
          >
    {
    };

    // format_kind_of<optional<Type>>
    //   trait: an optional is a range of the one element that it has, or of
    // none, but is not written as one, as C++26 says.
    template<typename Type>
    struct format_kind_of<optional<Type> >
        : integral_constant<range_format, range_format::disabled>
    {
    };

}  // internal

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    // format_kind
    //   constant: how a range is written. A program specialises it for a type
    // of its own.
    template<typename Range>
    constexpr range_format format_kind = internal::format_kind_of<Range>::value;

#endif


//==============================================================================
// 4.  INTERNAL: WHICH FORMATTER A TYPE HAS
//==============================================================================

namespace internal
{

    // format_kind_said
    //   trait: how a range is written, as a program says it with format_kind
    // where there are variable templates.
    template<typename Range>
    struct format_kind_said
#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES
        : integral_constant<range_format, format_kind<Range> >
#else
        : format_kind_of<Range>
#endif
    {
    };

    // format_range_written
    //   trait: whether a Range, const or not as it stands here, has elements
    // that can be written: false.
    template<typename Range,
             typename CharT,
             bool     IsRange = format_range_of<Range>::value>
    struct format_range_written
        : false_type
    {
    };

    // format_range_written<Range, CharT, true>
    //   trait: whether there is a formatter for them.
    template<typename Range,
             typename CharT>
    struct format_range_written<Range, CharT, true>
        : format_takes<typename format_range_of<Range>::written, CharT>
    {
    };

    // format_all
    //   trait: whether all of some values are true.
    template<bool... Values>
    struct format_all
        : is_same<integer_sequence<bool, true, Values...>,
                  integer_sequence<bool, Values..., true> >
    {
    };

    // format_is_written
    //   trait: whether an argument of Type can be written: as a const one, or
    // as what it is.
    template<typename Type,
             typename CharT>
    struct format_is_written
        : integral_constant
          <
              bool,
              (format_takes<const Type, CharT>::value)                  ||
              (format_takes<Type, CharT>::value)
          >
    {
    };

    // format_all_written
    //   trait: whether there is a formatter for every element of a pair or of a
    // tuple.
    template<typename Tuple,
             typename CharT>
    struct format_all_written;

    // format_all_written<Tuple<Types...>, CharT>
    //   trait: whether there is.
    template<template<typename...> class Tuple,
             typename...                 Types,
             typename                    CharT>
    struct format_all_written<Tuple<Types...>, CharT>
        : format_all
          <
              is_default_constructible
              <
                  formatter<typename remove_cvref<Types>::type, CharT>
              >::value...
          >
    {
    };

    // format_family
    //   enum: the formatters there are.
    enum class format_family
    {
        none,       // a type that is not written
        kept,       // one of <format>'s own types
        character,  // one of them that has the type ?
        reference,  // what stands for a bool
        range,
        tuple       // a pair or a tuple
    };

    // format_is_character
    //   trait: whether Type is a type of character.
    template<typename Type>
    struct format_is_character
        : integral_constant
          <
              bool,
              (is_same<Type, char>::value)                              ||
              (is_same<Type, wchar_t>::value)
          >
    {
    };

    // format_is_foreign
    //   trait: whether Type is a string, or an array, of characters that are
    // not CharT. None of them is written, not as a range either.
    template<typename Type,
             typename CharT>
    struct format_is_foreign
        : integral_constant
          <
              bool,
              (!is_void<typename format_string_of<Type>::type>::value)  ||
              ( (is_array<Type>::value) &&
                (format_is_character<
                     typename remove_cvref<
                         typename remove_extent<Type>::type>::type>::value) )
          >
    {
    };

    // format_family_of_range
    //   trait: the family of a type that is a range.
    template<typename     Range,
             typename     CharT,
             range_format Kind = format_kind_said<Range>::value>
    struct format_family_of_range
        : integral_constant
          <
              format_family,
              ( (format_range_written<const Range, CharT>::value) ||
                (format_range_written<Range, CharT>::value) )
                  ? format_family::range
                  : format_family::none
          >
    {
    };

    // format_family_of_range<Range, CharT, range_format::disabled>
    //   trait: none; its elements are not asked for, which may be itself.
    template<typename Range,
             typename CharT>
    struct format_family_of_range<Range, CharT, range_format::disabled>
        : integral_constant<format_family, format_family::none>
    {
    };

    // format_family_of_tuple
    //   trait: the family of a type that is a pair or a tuple.
    template<typename Tuple,
             typename CharT>
    struct format_family_of_tuple
        : integral_constant
          <
              format_family,
              (format_all_written<Tuple, CharT>::value) ? format_family::tuple
                                                        : format_family::none
          >
    {
    };

    // format_family_of
    //   trait: the family of a Type among characters of CharT.
    template<typename Type,
             typename CharT,
             format_argument Kind = format_argument_of<Type, CharT>::value>
    struct format_family_of
        : integral_constant
          <
              format_family,
              ( (Kind == format_argument::character)  ||
                (Kind == format_argument::text)       ||
                (Kind == format_argument::c_string) )
                  ? format_family::character
                  : format_family::kept
          >
    {
    };

    // format_family_of<Type, CharT, format_argument::handle>
    //   trait: that of a type which <format> has not itself.
    template<typename Type,
             typename CharT>
    struct format_family_of<Type, CharT, format_argument::handle>
        : conditional
          <
              (is_const<Type>::value)                                   ||
              (is_volatile<Type>::value)                                ||
              (format_is_foreign<Type, CharT>::value),
              integral_constant<format_family, format_family::none>,
              typename conditional
              <
                  format_is_bool_reference<Type>::value,
                  integral_constant<format_family, format_family::reference>,
                  typename conditional
                  <
                      format_range_of<Type>::value,
                      format_family_of_range<Type, CharT>,
                      typename conditional
                      <
                          (format_pair_of<Type>::value)                 ||
                          (format_tuple_of<Type>::value),
                          format_family_of_tuple<Type, CharT>,
                          integral_constant<format_family, format_family::none>
                      >::type
                  >::type
              >::type
          >::type
    {
    };

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_TRAITS_HPP
