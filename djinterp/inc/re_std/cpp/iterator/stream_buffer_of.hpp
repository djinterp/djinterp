/*******************************************************************************
* djinterp [re_std]                                         stream_buffer_of.hpp
*
* which library's stream buffer a stream buffer iterator reads or writes:
*   re_std has a basic_streambuf of its own and std has another. An iterator
* that names std's char_traits, as it does by itself, is over a buffer of std's,
* and so over a stream of std's; one that names re_std's char_traits is over a
* buffer of re_std's, which has them by itself.
*
* HOW TO USE
* ----------
*   Include it from istreambuf_iterator.hpp and ostreambuf_iterator.hpp; a
* program has no use for it.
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
* requires:  C++98 <--> C++26
* path:      /inc/re_std/cpp/iterator/stream_buffer_of.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_STREAM_BUFFER_OF_HPP
#define RE_STD_ITERATOR_STREAM_BUFFER_OF_HPP 1

// std
#include <iosfwd>  // basic_streambuf
// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// forward declarations
template<typename CharT,
         typename Traits>
class basic_streambuf;  // streambuf/basic_streambuf.hpp

template<typename CharT>
struct char_traits;  // string_view/char_traits.hpp

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

namespace internal
{

    // stream_buffer_of
    //   trait: the buffer for a character and its traits: std's.
    template<typename CharT,
             typename Traits>
    struct stream_buffer_of
    {
        // type
        //   type: std::basic_streambuf<CharT, Traits>.
        typedef std::basic_streambuf<CharT, Traits> type;
    };

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // stream_buffer_of<CharT, char_traits<CharT>>
    //   trait: re_std's.
    template<typename CharT>
    struct stream_buffer_of<CharT, re_std::char_traits<CharT> >
    {
        // type
        //   type: re_std::basic_streambuf<CharT>.
        typedef re_std::basic_streambuf<CharT, re_std::char_traits<CharT> >
            type;
    };

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // internal

}  // re_std


#endif  // RE_STD_ITERATOR_STREAM_BUFFER_OF_HPP
