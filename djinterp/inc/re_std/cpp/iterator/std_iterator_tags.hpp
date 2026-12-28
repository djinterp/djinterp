/*******************************************************************************
* djinterp [re_std]                                        std_iterator_tags.hpp
*
* std's iterator tags, for the iterators of re_std's containers:
*   std's algorithms and containers ask an iterator for one of std's own tags.
* An iterator of re_std's that names one of these is good to both, for re_std's
* iterator_traits reads std's tags as its own.
*
*   IN ONE PLACE, so that <iterator> is included here and not in each container.
* Nothing in it is for a program.
*
* HOW TO USE
* ----------
*   Include this header from the headers of re_std's containers and ranges that
* define an iterator.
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
* path:      /inc/re_std/cpp/iterator/std_iterator_tags.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_ITERATOR_TAGS_HPP
#define RE_STD_ITERATOR_TAGS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// std
#include <iterator>  // input_iterator_tag ... contiguous_iterator_tag
// re_std
#include "./bidirectional_iterator_tag.hpp"  // bidirectional_iterator_tag
#include "./contiguous_iterator_tag.hpp"     // contiguous_iterator_tag
#include "./forward_iterator_tag.hpp"        // forward_iterator_tag
#include "./input_iterator_tag.hpp"          // input_iterator_tag
#include "./output_iterator_tag.hpp"         // output_iterator_tag
#include "./random_access_iterator_tag.hpp"  // random_access_iterator_tag


namespace re_std
{

namespace internal
{

    // std_output_tag
    //   type: that of an iterator that is written through alone.
    typedef std::output_iterator_tag std_output_tag;

    // std_input_tag
    //   type: that of an iterator that reads, once.
    typedef std::input_iterator_tag std_input_tag;

    // std_forward_tag
    //   type: that of one that may go the same way again.
    typedef std::forward_iterator_tag std_forward_tag;

    // std_bidirectional_tag
    //   type: that of one that goes back as well.
    typedef std::bidirectional_iterator_tag std_bidirectional_tag;

    // std_random_access_tag
    //   type: that of one that goes any distance in a step.
    typedef std::random_access_iterator_tag std_random_access_tag;

    // std_contiguous_tag
    //   type: that of one whose elements lie side by side: re_std's own below
    // C++20, where std has none.
    #if RE_STD_LANG_IS_CPP20_OR_HIGHER
        typedef std::contiguous_iterator_tag std_contiguous_tag;
    #else
        typedef contiguous_iterator_tag std_contiguous_tag;
    #endif

    // std_tag_of
    //   trait: std's tag for one of re_std's; any other tag itself. An iterator
    // that adapts another gives it on so.
    template<typename Tag>
    struct std_tag_of
    {
        // type
        //   type: Tag.
        typedef Tag type;
    };

    // std_tag_of<output_iterator_tag>
    //   trait: std's.
    template<>
    struct std_tag_of<output_iterator_tag>
    {
        // type
        //   type: std's tag.
        typedef std_output_tag type;
    };

    // std_tag_of<input_iterator_tag>
    //   trait: std's.
    template<>
    struct std_tag_of<input_iterator_tag>
    {
        // type
        //   type: std's tag.
        typedef std_input_tag type;
    };

    // std_tag_of<forward_iterator_tag>
    //   trait: std's.
    template<>
    struct std_tag_of<forward_iterator_tag>
    {
        // type
        //   type: std's tag.
        typedef std_forward_tag type;
    };

    // std_tag_of<bidirectional_iterator_tag>
    //   trait: std's.
    template<>
    struct std_tag_of<bidirectional_iterator_tag>
    {
        // type
        //   type: std's tag.
        typedef std_bidirectional_tag type;
    };

    // std_tag_of<random_access_iterator_tag>
    //   trait: std's.
    template<>
    struct std_tag_of<random_access_iterator_tag>
    {
        // type
        //   type: std's tag.
        typedef std_random_access_tag type;
    };

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    // std_tag_of<contiguous_iterator_tag>
    //   trait: std's.
    template<>
    struct std_tag_of<contiguous_iterator_tag>
    {
        // type
        //   type: std's tag.
        typedef std_contiguous_tag type;
    };

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // internal

}  // re_std


#endif  // RE_STD_ITERATOR_TAGS_HPP
