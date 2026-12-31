/*******************************************************************************
* re_std [format]                                          adaptor_formatter.hpp
*
* How a container adaptor is written:
*   a stack, a queue or a priority queue as the elements of its container, in
* the container's order: [1, 2, 3], where the top of a stack comes last, the
* front of a queue first, and the greatest of a priority queue first with the
* others as they stand in the heap. The options are those of a range.
*
* HOW TO USE
* ----------
*   ../stack/stack_format.hpp and ../queue/queue_format.hpp include this one; a
* program has no need to.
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
* path:      /include/re_std/cpp/format/adaptor_formatter.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_FORMAT_ADAPTOR_FORMATTER_HPP
#define RE_STD_FORMAT_ADAPTOR_FORMATTER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./format_parse_context.hpp"  // basic_format_parse_context
#include "./format_traits.hpp"         // format_range_of, format_range_written
#include "./formatter.hpp"             // formatter_chosen
#include "./range_formatter.hpp"       // formatter_of_range
#include "../memory/container_adaptor.hpp"       // adaptor_key
#include "../type_traits/conditional.hpp"        // conditional
#include "../type_traits/integral_constant.hpp"  // integral_constant


namespace re_std
{
namespace internal
{

    // adaptor_is_written
    //   trait: whether a Container, and so what is made of it, can be written:
    // there is a formatter for it, and for its elements one by one.
    template<typename Container,
             typename CharT>
    struct adaptor_is_written
        : integral_constant
          <
              bool,
              (format_is_written<Container, CharT>::value) &&
              ( (format_range_written<const Container, CharT>::value) ||
                (format_range_written<Container, CharT>::value) )
          >
    {
    };

    // adaptor_formatter
    //   class: the formatter of an Adaptor whose container cannot be written:
    // it can be neither made nor copied.
    template<typename Adaptor,
             typename CharT,
             bool     IsWritten = adaptor_is_written
                                  <
                                      typename Adaptor::container_type,
                                      CharT
                                  >::value>
    class adaptor_formatter
        : public formatter_chosen<Adaptor, CharT, format_family::none>
    {
    };

    // adaptor_formatter<Adaptor, CharT, true>
    //   class: the formatter of an Adaptor. It takes a const one where the
    // elements of a const container can be written.
    template<typename Adaptor,
             typename CharT>
    class adaptor_formatter<Adaptor, CharT, true>
    {
        typedef typename Adaptor::container_type container;

        // is_const
        //   constant: whether it does.
        static constexpr bool is_const =
            format_range_written<const container, CharT>::value;

        // container_type, adaptor_type
        //   types: the container and the Adaptor, const or not.
        typedef typename conditional
        <
            is_const,
            const container,
            container
        >::type container_type;
        typedef typename conditional
        <
            is_const,
            const Adaptor,
            Adaptor
        >::type adaptor_type;

        // underlying_type
        //   type: what writes the container: always as a sequence, as std has
        // it, though the container may be written otherwise by itself.
        typedef formatter_of_range
        <
            typename format_range_of<container_type>::type,
            CharT,
            range_format::sequence
        > underlying_type;

    public:
        /**
         * @brief Reads the options, which are those of a range.
         *
         * @param[in,out] _context  they.
         * @return their end.
         * @throws format_error if they are wrong.
         */
        RE_STD_CONSTEXPR_CPP20
        typename basic_format_parse_context<CharT>::iterator
        parse(
            basic_format_parse_context<CharT>& _context
        )
        {
            return m_underlying.parse(_context);
        }

        /**
         * @brief Writes an adaptor.
         *
         * @param[in]     _adaptor  the adaptor.
         * @param[in,out] _context  where to write.
         * @return the iterator behind it.
         * @throws format_error if a width that is an argument is wrong.
         */
        template<typename Context>
        RE_STD_CONSTEXPR_CPP20
        typename Context::iterator
        format(
            adaptor_type& _adaptor,
            Context&      _context
        ) const
        {
            return m_underlying.format(adaptor_key::of(_adaptor),
                                       _context);
        }

    private:
        underlying_type m_underlying;
    };

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FORMAT_ADAPTOR_FORMATTER_HPP
