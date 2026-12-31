/*******************************************************************************
* re_std [format]                                                 format_arg.hpp
*
* An argument of format, whatever its type:
*   basic_format_arg keeps a value as one of a few types: bool, a character,
* int, long long and what is unsigned of them, the three floating-point types, a
* string, and a pointer. A value of any other type stays where it is, and a
* handle knows it and its formatter. So a call with a hundred kinds of argument
* needs one function that writes, and no more.
*
*   visit_format_arg and the member visit call a function with the value.
*
* HOW TO USE
* ----------
*   Include this header for re_std::basic_format_arg and
* re_std::visit_format_arg, part of re_std's <format>. A program that calls
* format has no need to.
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
* path:      /include/re_std/cpp/format/format_arg.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: WHAT A TYPE IS KEPT AS
    --------------------------------
2.  BASIC_FORMAT_ARG
    ----------------
3.  VISIT_FORMAT_ARG
    ----------------
*/

#ifndef RE_STD_FORMAT_ARG_HPP
#define RE_STD_FORMAT_ARG_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./format_fwd.hpp"                        // formatter
#include "./format_parse_context.hpp"              // format_argument
#include "./format_sink.hpp"                       // format_sink_iterator
#include "../memory/addressof.hpp"                 // addressof
#include "../string_view/basic_string_view.hpp"    // basic_string_view
#include "../type_traits/conditional.hpp"          // conditional
#include "../type_traits/decay.hpp"                // decay
#include "../type_traits/enable_if.hpp"            // enable_if
#include "../type_traits/integral_constant.hpp"    // integral_constant
#include "../type_traits/is_default_constructible.hpp"  // the trait
#include "../type_traits/is_null_pointer.hpp"      // is_null_pointer
#include "../type_traits/is_same.hpp"              // is_same
#include "../type_traits/remove_const.hpp"         // remove_const
#include "../type_traits/void_t.hpp"               // void_t
#include "../utility/declval.hpp"                  // declval
#include "../utility/forward.hpp"                  // forward
#include "../variant/monostate.hpp"                // monostate

// std
#include <cstddef>  // size_t


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: WHAT A TYPE IS KEPT AS
//==============================================================================

namespace internal
{

    // format_integer
    //   trait: what an integer of the language is kept as; none for every other
    // type, bool and the characters among them.
    template<typename Type>
    struct format_integer
        : integral_constant<format_argument, format_argument::none>
    {
    };

    // format_integer<...>
    //   trait: int or long long, or what is unsigned of them, whichever takes
    // the type first.
    template<>
    struct format_integer<signed char>
        : integral_constant<format_argument, format_argument::integer>
    {
    };

    template<>
    struct format_integer<short>
        : integral_constant<format_argument, format_argument::integer>
    {
    };

    template<>
    struct format_integer<int>
        : integral_constant<format_argument, format_argument::integer>
    {
    };

    template<>
    struct format_integer<long>
        : integral_constant
          <
              format_argument,
              (sizeof(long) == sizeof(int))
                  ? format_argument::integer
                  : format_argument::long_integer
          >
    {
    };

    template<>
    struct format_integer<long long>
        : integral_constant<format_argument, format_argument::long_integer>
    {
    };

    template<>
    struct format_integer<unsigned char>
        : integral_constant<format_argument, format_argument::unsigned_integer>
    {
    };

    template<>
    struct format_integer<unsigned short>
        : integral_constant<format_argument, format_argument::unsigned_integer>
    {
    };

    template<>
    struct format_integer<unsigned int>
        : integral_constant<format_argument, format_argument::unsigned_integer>
    {
    };

    template<>
    struct format_integer<unsigned long>
        : integral_constant
          <
              format_argument,
              (sizeof(long) == sizeof(int))
                  ? format_argument::unsigned_integer
                  : format_argument::unsigned_long_integer
          >
    {
    };

    template<>
    struct format_integer<unsigned long long>
        : integral_constant<format_argument,
                            format_argument::unsigned_long_integer>
    {
    };

    // format_string_of
    //   trait: the characters of a string or of a view of one, std's or
    // re_std's; void for every other type. A string says so by its members, and
    // by substr, which gives one of the same type: a class derived from one is
    // none, and is written as the range it is.
    template<typename Type,
             typename = void>
    struct format_string_of
    {
        // type
        //   type: void.
        typedef void type;
    };

    // format_string_of<Type, ...>
    //   trait: its value_type.
    template<typename Type>
    struct format_string_of
    <
        Type,
        void_t<typename Type::traits_type,
               typename Type::value_type,
               decltype(re_std::declval<const Type&>().data()),
               typename enable_if
               <
                   is_same
                   <
                       decltype(re_std::declval<const Type&>().substr(0, 0)),
                       Type
                   >::value
               >::type>
    >
    {
        // type
        //   type: the characters.
        typedef typename Type::value_type type;
    };

    // format_is_c_string
    //   trait: whether Type is a pointer to CharT, or an array of it.
    template<typename Type,
             typename CharT>
    struct format_is_c_string
        : integral_constant
          <
              bool,
              (is_same<typename decay<Type>::type, CharT*>::value) ||
              (is_same<typename decay<Type>::type, const CharT*>::value)
          >
    {
    };

    // format_argument_of
    //   trait: what an argument of Type, which is not const, is kept as among
    // characters of CharT: one of the types <format> has, or a handle to it.
    template<typename Type,
             typename CharT>
    struct format_argument_of
        : integral_constant
          <
              format_argument,
              (is_same<Type, bool>::value)
                  ? format_argument::boolean :
              ( (is_same<Type, CharT>::value) ||
                ( (is_same<Type, char>::value) &&
                  (is_same<CharT, wchar_t>::value) ) )
                  ? format_argument::character :
              (format_integer<Type>::value != format_argument::none)
                  ? format_integer<Type>::value :
              (is_same<Type, float>::value)
                  ? format_argument::single :
              (is_same<Type, double>::value)
                  ? format_argument::real :
              (is_same<Type, long double>::value)
                  ? format_argument::long_real :
              (is_same<typename format_string_of<Type>::type, CharT>::value)
                  ? format_argument::text :
              (format_is_c_string<Type, CharT>::value)
                  ? format_argument::c_string :
              ( (is_same<Type, void*>::value)        ||
                (is_same<Type, const void*>::value)  ||
                (is_null_pointer<Type>::value) )
                  ? format_argument::pointer
                  : format_argument::handle
          >
    {
    };

    // format_kept
    //   trait: the type of what is kept as Kind.
    template<format_argument Kind,
             typename        CharT>
    struct format_kept;

    // format_kept<...>
    //   trait: one for each kind.
    template<typename CharT>
    struct format_kept<format_argument::boolean, CharT>
    {
        // type
        //   type: bool.
        typedef bool type;
    };

    template<typename CharT>
    struct format_kept<format_argument::character, CharT>
    {
        // type
        //   type: CharT.
        typedef CharT type;
    };

    template<typename CharT>
    struct format_kept<format_argument::integer, CharT>
    {
        // type
        //   type: int.
        typedef int type;
    };

    template<typename CharT>
    struct format_kept<format_argument::unsigned_integer, CharT>
    {
        // type
        //   type: unsigned int.
        typedef unsigned int type;
    };

    template<typename CharT>
    struct format_kept<format_argument::long_integer, CharT>
    {
        // type
        //   type: long long.
        typedef long long type;
    };

    template<typename CharT>
    struct format_kept<format_argument::unsigned_long_integer, CharT>
    {
        // type
        //   type: unsigned long long.
        typedef unsigned long long type;
    };

    template<typename CharT>
    struct format_kept<format_argument::single, CharT>
    {
        // type
        //   type: float.
        typedef float type;
    };

    template<typename CharT>
    struct format_kept<format_argument::real, CharT>
    {
        // type
        //   type: double.
        typedef double type;
    };

    template<typename CharT>
    struct format_kept<format_argument::long_real, CharT>
    {
        // type
        //   type: long double.
        typedef long double type;
    };

    template<typename CharT>
    struct format_kept<format_argument::c_string, CharT>
    {
        // type
        //   type: const CharT*.
        typedef const CharT* type;
    };

    template<typename CharT>
    struct format_kept<format_argument::text, CharT>
    {
        // type
        //   type: basic_string_view<CharT>.
        typedef basic_string_view<CharT> type;
    };

    template<typename CharT>
    struct format_kept<format_argument::pointer, CharT>
    {
        // type
        //   type: const void*.
        typedef const void* type;
    };

    // format_kind_c
    //   type: a kind as a type.
    template<format_argument Kind>
    using format_kind_c = integral_constant<format_argument, Kind>;

    /**
     * @brief Makes a value the one it is kept as.
     *
     * @param[in] _value  the value.
     * @return it.
     */
    template<typename        CharT,
             typename        Type,
             format_argument Kind>
    RE_STD_CONSTEXPR_CPP20
    typename format_kept<Kind, CharT>::type
    format_keep(
        Type& _value,
        format_kind_c<Kind>
    ) noexcept
    {
        return static_cast<typename format_kept<Kind, CharT>::type>(_value);
    }

    /**
     * @brief Makes a character one of CharT. One of char among those of wchar_t
     *        has the value it has as unsigned.
     *
     * @param[in] _value  the character.
     * @return it.
     */
    template<typename CharT,
             typename Type>
    RE_STD_CONSTEXPR_CPP20
    CharT
    format_keep(
        Type& _value,
        format_kind_c<format_argument::character>
    ) noexcept
    {
        typedef typename conditional
        <
            is_same<typename remove_const<Type>::type, CharT>::value,
            CharT,
            unsigned char
        >::type unit;

        return static_cast<CharT>(static_cast<unit>(_value));
    }

    /**
     * @brief Makes a string a view of it.
     *
     * @param[in] _value  the string.
     * @return the view.
     */
    template<typename CharT,
             typename Type>
    RE_STD_CONSTEXPR_CPP20
    basic_string_view<CharT>
    format_keep(
        Type& _value,
        format_kind_c<format_argument::text>
    ) noexcept
    {
        return basic_string_view<CharT>(_value.data(),
                                        _value.size());
    }

    // format_takes
    //   trait: whether a formatter can write a Type, const or not as it stands
    // here: false.
    template<typename Type,
             typename CharT,
             typename = void>
    struct format_takes
        : false_type
    {
    };

    // format_takes<Type, CharT, ...>
    //   trait: whether formatter is there for it, and its format can be called.
    template<typename Type,
             typename CharT>
    struct format_takes
    <
        Type,
        CharT,
        void_t<decltype(
            re_std::declval
            <
                const formatter<typename remove_const<Type>::type, CharT>&
            >().format(
                re_std::declval<Type&>(),
                re_std::declval<
                    basic_format_context<format_sink_iterator<CharT>,
                                         CharT>&>()))>
    >
        : is_default_constructible
          <
              formatter<typename remove_const<Type>::type, CharT>
          >
    {
    };

    /**
     * @brief Writes an object that <format> has no type of its own for, by its
     *        formatter.
     *
     * @param[in,out] _options  its options.
     * @param[in,out] _context  where to write.
     * @param[in]     _object   the object.
     */
    template<typename Type,
             typename Context>
    RE_STD_CONSTEXPR_CPP20
    void
    format_write_object(
        basic_format_parse_context<typename Context::char_type>& _options,
        Context&                                                 _context,
        const void*                                              _object
    )
    {
        formatter<typename remove_const<Type>::type,
                  typename Context::char_type> written;

        _options.advance_to(written.parse(_options));
        _context.advance_to(
            written.format(*static_cast<Type*>(const_cast<void*>(_object)),
                           _context));

        return;
    }

    // format_visitor
    //   struct: a function whose result is made a Result.
    template<typename Result,
             typename Visitor>
    struct format_visitor
    {
        Visitor& m_visitor;

        /**
         * @brief Calls the function.
         *
         * @param[in] _value  the value.
         * @return what it returns.
         */
        template<typename Type>
        RE_STD_CONSTEXPR_CPP20
        Result
        operator()(
            Type& _value
        ) const
        {
            return static_cast<Result>(
                re_std::forward<Visitor>(m_visitor)(_value));
        }
    };

    // format_making
    //   struct: marks the constructor of basic_format_arg that takes a value,
    // which is no conversion.
    struct format_making
    {
    };

}  // internal


//==============================================================================
// 2.  BASIC_FORMAT_ARG
//==============================================================================

// basic_format_arg
//   class: an argument: its value where <format> has a type for it, else a
// handle, which calls the formatter of its type.
template<typename Context>
class basic_format_arg
{
    typedef typename Context::char_type CharT;

public:
    // handle
    //   class: an argument of a type that <format> has not itself.
    class handle
    {
    public:
        // writer
        //   type: the function that writes it.
        typedef void (*writer)(basic_format_parse_context<CharT>&,
                               Context&,
                               const void*);

        /**
         * @brief Makes one to no object.
         */
        RE_STD_CONSTEXPR_CPP20
        handle() noexcept
            : m_object(nullptr),
              m_write(nullptr)
        {}

        /**
         * @brief Makes one to an object.
         *
         * @note    re_std's own.
         *
         * @param[in] _object  the object.
         * @param[in] _write   what writes it.
         */
        RE_STD_CONSTEXPR_CPP20
        handle(
            const void* _object,
            writer      _write
        ) noexcept
            : m_object(_object),
              m_write(_write)
        {}

        /**
         * @brief Writes the object by its formatter.
         *
         * @param[in,out] _options  its options.
         * @param[in,out] _context  where to write.
         */
        RE_STD_CONSTEXPR_CPP20
        void
        format(
            basic_format_parse_context<CharT>& _options,
            Context&                           _context
        ) const
        {
            m_write(_options,
                    _context,
                    m_object);

            return;
        }

    private:
        const void* m_object;
        writer      m_write;
    };

    /**
     * @brief Makes none.
     */
    RE_STD_CONSTEXPR_CPP20
    basic_format_arg() noexcept
        : m_value(),
          m_kind(internal::format_argument::none)
    {}

    /**
     * @brief Makes one of a value.
     *
     * @note    re_std's own: a program calls make_format_args.
     *
     * @param[in] _value  the value; one that is kept by a handle, a string or
     *                    an array has to be there as long as this is.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    basic_format_arg(
        internal::format_making,
        Type& _value
    ) noexcept
        : m_value(),
          m_kind(internal::format_argument_of<
                     typename remove_const<Type>::type,
                     CharT>::value)
    {
        typedef internal::format_argument_of
        <
            typename remove_const<Type>::type,
            CharT
        > kept;

        m_keep(_value,
               internal::format_kind_c<kept::value>());
    }

    /**
     * @brief Tells whether there is an argument.
     *
     * @return true if there is.
     */
    RE_STD_CONSTEXPR_CPP20 explicit
    operator bool() const noexcept
    {
        return m_kind != internal::format_argument::none;
    }

    /**
     * @brief Gives what the argument is kept as.
     *
     * @note    re_std's own.
     *
     * @return it.
     */
    RE_STD_CONSTEXPR_CPP20
    internal::format_argument
    kind() const noexcept
    {
        return m_kind;
    }

    /**
     * @brief Calls a function with the value, whatever its type (C++26).
     *
     * @param[in] _visitor  the function; it takes a monostate, every type an
     *                      argument is kept as, and a handle.
     * @return what it returns, which is of one type for all of them.
     */
    template<typename Visitor>
    RE_STD_CONSTEXPR_CPP20
    auto
    visit(
        Visitor&& _visitor
    ) const -> decltype(re_std::forward<Visitor>(_visitor)(
        re_std::declval<monostate&>()))
    {
        value_type value = m_value;

        switch (m_kind)
        {
            case internal::format_argument::none:
                break;

            case internal::format_argument::boolean:
                return re_std::forward<Visitor>(_visitor)(
                    value.m_boolean);

            case internal::format_argument::character:
                return re_std::forward<Visitor>(_visitor)(
                    value.m_character);

            case internal::format_argument::integer:
                return re_std::forward<Visitor>(_visitor)(
                    value.m_integer);

            case internal::format_argument::unsigned_integer:
                return re_std::forward<Visitor>(_visitor)(
                    value.m_unsigned_integer);

            case internal::format_argument::long_integer:
                return re_std::forward<Visitor>(_visitor)(
                    value.m_long_integer);

            case internal::format_argument::unsigned_long_integer:
                return re_std::forward<Visitor>(_visitor)(
                    value.m_unsigned_long_integer);

            case internal::format_argument::single:
                return re_std::forward<Visitor>(_visitor)(
                    value.m_single);

            case internal::format_argument::real:
                return re_std::forward<Visitor>(_visitor)(
                    value.m_real);

            case internal::format_argument::long_real:
                return re_std::forward<Visitor>(_visitor)(
                    value.m_long_real);

            case internal::format_argument::c_string:
                return re_std::forward<Visitor>(_visitor)(
                    value.m_c_string);

            case internal::format_argument::text:
            {
                basic_string_view<CharT> text(value.m_text.data,
                                              value.m_text.size);

                return re_std::forward<Visitor>(_visitor)(text);
            }

            case internal::format_argument::pointer:
                return re_std::forward<Visitor>(_visitor)(
                    value.m_pointer);

            case internal::format_argument::handle:
            {
                handle object(value.m_object.object,
                              value.m_object.write);

                return re_std::forward<Visitor>(_visitor)(object);
            }
        }

        monostate none;

        return re_std::forward<Visitor>(_visitor)(none);
    }

    /**
     * @brief Calls a function with the value, and gives what it returns as a
     *        type (C++26).
     *
     * @param[in] _visitor  the function.
     * @return it.
     */
    template<typename Result,
             typename Visitor>
    RE_STD_CONSTEXPR_CPP20
    Result
    visit(
        Visitor&& _visitor
    ) const
    {
        return visit(internal::format_visitor<Result, Visitor>{_visitor});
    }

private:
    // text_type
    //   struct: a view of a string, as a union may keep it.
    struct text_type
    {
        const CharT* data;
        std::size_t  size;
    };

    // object_type
    //   struct: a handle, as a union may keep it.
    struct object_type
    {
        const void*             object;
        typename handle::writer write;
    };

    // value_type
    //   union: the value, as one of the types there are.
    union value_type
    {
        bool               m_boolean;
        CharT              m_character;
        int                m_integer;
        unsigned int       m_unsigned_integer;
        long long          m_long_integer;
        unsigned long long m_unsigned_long_integer;
        float              m_single;
        double             m_real;
        long double        m_long_real;
        const CharT*       m_c_string;
        text_type          m_text;
        const void*        m_pointer;
        object_type        m_object;

        /**
         * @brief Makes it false.
         */
        constexpr
        value_type() noexcept
            : m_boolean(false)
        {}
    };

    value_type                m_value;
    internal::format_argument m_kind;

    /**
     * @brief Keeps a value as its kind has it.
     *
     * @param[in] _value  the value.
     * @param[in] _kind   the kind.
     */
    template<typename                  Type,
             internal::format_argument Kind>
    RE_STD_CONSTEXPR_CPP20
    void
    m_keep(
        Type&                         _value,
        internal::format_kind_c<Kind> _kind
    ) noexcept
    {
        m_put(internal::format_keep<CharT>(_value,
                                           _kind));

        return;
    }

    /**
     * @brief Keeps a handle to an object, and has its formatter take it const,
     *        where that does.
     *
     * @param[in] _value  the object.
     */
    template<typename Type>
    RE_STD_CONSTEXPR_CPP20
    void
    m_keep(
        Type& _value,
        internal::format_kind_c<internal::format_argument::handle>
    ) noexcept
    {
        typedef typename conditional
        <
            internal::format_takes<const Type, CharT>::value,
            const Type,
            Type
        >::type taken;

        m_value.m_object = object_type
        {
            static_cast<const void*>(re_std::addressof(_value)),
            &internal::format_write_object<taken, Context>
        };

        return;
    }

    /**
     * @brief Keeps one of these.
     *
     * @param[in] _value  the value.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_put(
        bool _value
    ) noexcept
    {
        m_value.m_boolean = _value;

        return;
    }

    /**
     * @brief Keeps one of these.
     *
     * @param[in] _value  the value.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_put(
        CharT _value
    ) noexcept
    {
        m_value.m_character = _value;

        return;
    }

    /**
     * @brief Keeps one of these.
     *
     * @param[in] _value  the value.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_put(
        int _value
    ) noexcept
    {
        m_value.m_integer = _value;

        return;
    }

    /**
     * @brief Keeps one of these.
     *
     * @param[in] _value  the value.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_put(
        unsigned int _value
    ) noexcept
    {
        m_value.m_unsigned_integer = _value;

        return;
    }

    /**
     * @brief Keeps one of these.
     *
     * @param[in] _value  the value.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_put(
        long long _value
    ) noexcept
    {
        m_value.m_long_integer = _value;

        return;
    }

    /**
     * @brief Keeps one of these.
     *
     * @param[in] _value  the value.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_put(
        unsigned long long _value
    ) noexcept
    {
        m_value.m_unsigned_long_integer = _value;

        return;
    }

    /**
     * @brief Keeps one of these.
     *
     * @param[in] _value  the value.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_put(
        float _value
    ) noexcept
    {
        m_value.m_single = _value;

        return;
    }

    /**
     * @brief Keeps one of these.
     *
     * @param[in] _value  the value.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_put(
        double _value
    ) noexcept
    {
        m_value.m_real = _value;

        return;
    }

    /**
     * @brief Keeps one of these.
     *
     * @param[in] _value  the value.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_put(
        long double _value
    ) noexcept
    {
        m_value.m_long_real = _value;

        return;
    }

    /**
     * @brief Keeps one of these.
     *
     * @param[in] _value  the value.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_put(
        const CharT* _value
    ) noexcept
    {
        m_value.m_c_string = _value;

        return;
    }

    /**
     * @brief Keeps one of these.
     *
     * @param[in] _value  the value.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_put(
        basic_string_view<CharT> _value
    ) noexcept
    {
        m_value.m_text = text_type
        {
            _value.data(),
            _value.size()
        };

        return;
    }

    /**
     * @brief Keeps one of these.
     *
     * @param[in] _value  the value.
     */
    RE_STD_CONSTEXPR_CPP20
    void
    m_put(
        const void* _value
    ) noexcept
    {
        m_value.m_pointer = _value;

        return;
    }
};


//==============================================================================
// 3.  VISIT_FORMAT_ARG
//==============================================================================

/**
 * @brief Calls a function with the value of an argument, whatever its type.
 *
 * @note    C++26 has the member visit for it.
 *
 * @param[in] _visitor   the function; it takes a monostate, every type an
 *                       argument is kept as, and a handle.
 * @param[in] _argument  the argument.
 * @return what it returns, which is of one type for all of them.
 */
template<typename Visitor,
         typename Context>
RE_STD_CONSTEXPR_CPP20
auto
visit_format_arg(
    Visitor&&                 _visitor,
    basic_format_arg<Context> _argument
) -> decltype(_argument.visit(re_std::forward<Visitor>(_visitor)))
{
    return _argument.visit(re_std::forward<Visitor>(_visitor));
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_ARG_HPP
