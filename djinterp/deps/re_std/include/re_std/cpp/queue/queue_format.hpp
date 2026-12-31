/*******************************************************************************
* re_std [queue]                                                queue_format.hpp
*
* The formatters of a queue and of a priority queue:
*   the elements of a queue from the front to the back, and those of a priority
* queue as they stand in its heap: the greatest is the first, and the others
* are in no order that says much. Both are written as a range is, and with the
* same options.
*
* HOW TO USE
* ----------
*   The umbrellas ./queue and ../format/format include this one where both are
* there, whichever comes first.
*
*   re_std::format("{}", queue);        // [1, 2, 3], where 1 is the front
*   re_std::format("{:n:#x}", queue);   // 0x1, 0x2, 0x3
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
* path:      /include/re_std/cpp/queue/queue_format.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef RE_STD_QUEUE_FORMAT_HPP
#define RE_STD_QUEUE_FORMAT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "./priority_queue.hpp"             // priority_queue
#include "./queue.hpp"                      // queue
#include "../format/adaptor_formatter.hpp"  // adaptor_formatter
#include "../format/formatter.hpp"          // formatter


namespace re_std
{

// formatter<queue<Type, Container>, CharT>
//   struct: that of a queue whose container can be written.
template<typename Type,
         typename Container,
         typename CharT>
struct formatter<queue<Type, Container>, CharT>
    : internal::adaptor_formatter<queue<Type, Container>, CharT>
{
};

// formatter<priority_queue<Type, Container, Compare>, CharT>
//   struct: that of a priority queue whose container can be written.
template<typename Type,
         typename Container,
         typename Compare,
         typename CharT>
struct formatter<priority_queue<Type, Container, Compare>, CharT>
    : internal::adaptor_formatter
      <
          priority_queue<Type, Container, Compare>,
          CharT
      >
{
};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_QUEUE_FORMAT_HPP
