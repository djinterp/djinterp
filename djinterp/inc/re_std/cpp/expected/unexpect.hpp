/*******************************************************************************
* djinterp [re_std]                                                 unexpect.hpp
*
* unexpect_t and unexpect:
*   The tag that asks an expected to make an error, in place, of what follows
* it.
*
* HOW TO USE
* ----------
*   Include this header for re_std::unexpect_t and re_std::unexpect, part of
* re_std's <expected>:
*
*     re_std::expected<int, std::string> e(re_std::unexpect, 3u, '-');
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
* path:      /inc/re_std/cpp/expected/unexpect.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.19
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_EXPECTED_UNEXPECT_HPP
#define RE_STD_EXPECTED_UNEXPECT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration


namespace re_std
{

// unexpect_t
//   struct: the tag.
struct unexpect_t
{
    /**
     * @brief Makes the tag; by name alone, so that {} is not taken for one.
     */
    RE_STD_CONSTEXPR explicit
    unexpect_t() RE_STD_NOEXCEPT
    {}
};

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // unexpect
    //   constant: the one to give. One of its own in each translation unit
    // before C++17: there is nothing in it.
    #if RE_STD_LANG_HAS_INLINE_VARIABLES
        inline
    #endif
    RE_STD_CONSTEXPR unexpect_t unexpect{};

#else

namespace internal
{

    // unexpect_holder
    //   struct: has the constant at C++98: a template, so that its member can
    // be defined in a header.
    template<typename Dummy>
    struct unexpect_holder
    {
        static const unexpect_t value;
    };

    template<typename Dummy>
    const unexpect_t unexpect_holder<Dummy>::value = unexpect_t();

}  // internal

// unexpect
//   constant: the one to give.
static const unexpect_t& unexpect = internal::unexpect_holder<void>::value;

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // re_std


#endif  // RE_STD_EXPECTED_UNEXPECT_HPP
