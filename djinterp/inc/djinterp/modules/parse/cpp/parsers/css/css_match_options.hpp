/*******************************************************************************
* djinterp [parse]                                         css_match_options.hpp
*
* CSS selector matching's options: what a host registers.
*   A DStyleMatchOptions maps each state pseudo-class a host cares about to
* the bit that stands for it in a target view's state flags (:hover to bit 0,
* :focus to bit 1), and may carry a callback, DStylePseudoCallback, that
* answers any pseudo-class not in that registry, functional ones among them.
* css_match.hpp, which includes this header, and css_engine.hpp's engine take
* it by const reference.
*
* HOW TO USE
* ----------
*   Register the states, give the callback where one is needed, and pass the
* options to a match:
*         DStyleMatchOptions options;
*         options.register_state("hover", 0u);
*         options.m_pseudo_callback = my_pseudo;
*
* OPTIONS
* -------
*   DStyleMatchOptions: m_state_bits (with register_state and
* find_state_bit), and m_pseudo_callback with its user pointer, m_pseudo_user.
*
* CONFIGURATION
* -------------
*   Compiles from C++11; below it this file is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/parsers/css/css_match_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  DStylePseudoCallback
    2.  DStyleMatchOptions
*/

#ifndef DJINTERP_PARSE_PARSERS_CSS_MATCH_OPTIONS_HPP
#define DJINTERP_PARSE_PARSERS_CSS_MATCH_OPTIONS_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error, as
// css_match.hpp is.
#include "../../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <utility>  // std::pair, std::make_pair
#include <vector>   // std::vector
// djinterp
#include "../../../../../cpp/djinterp.hpp"  // framework root


NS_DJINTERP
NS_CSS

// forward declarations
struct DStyleTargetView;


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    DStylePseudoCallback
//------------------------------------------------------------------------------
// DStylePseudoCallback
//   typedef: callback signature for evaluating functional and
// otherwise-unregistered pseudo-class selectors.  Returning true
// means the pseudo matched the target.
//
//   _name is the pseudo-class identifier (no leading colon).
//   _arg is the raw text between the parens, or "" if argless.
//   _target is the target being tested.
//   _user is the opaque pointer provided in DStyleMatchOptions.
typedef bool (*DStylePseudoCallback)
(
    const char*                 _name,
    const char*                 _arg,
    const DStyleTargetView&    _target,
    void*                       _user
);

// 1.2    DStyleMatchOptions
//------------------------------------------------------------------------------
// DStyleMatchOptions
//   struct: configuration for selector matching.  Hosts register
// the bit position of each pseudo-state they care about (e.g.
// "hover" -> bit 0, "focus" -> bit 1) and may install a callback
// that handles any pseudo-class not in the bit registry.
//
//   The struct is intentionally trivial - no virtual dispatch.
// Pass it by const reference into match_* functions.
struct DStyleMatchOptions
{
    // state_bits
    //   map from pseudo-class name -> bit index in
    // DStyleTargetView::m_state_flags.  Linear scan; intended for
    // small (~16) registries.  Hosts with many states should
    // build their own faster lookup and bypass this struct.
    std::vector<std::pair<std::string, unsigned> >  m_state_bits;

    DStylePseudoCallback                            m_pseudo_callback;
    void*                                            m_pseudo_user;

    DStyleMatchOptions()
        : m_state_bits      ()
        , m_pseudo_callback (nullptr)
        , m_pseudo_user     (nullptr)
    {}

    // register_state
    //   member: convenience for adding a state-bit mapping.
    void register_state(
        const std::string& _name,
        unsigned           _bit
    )
    {
        m_state_bits.push_back(std::make_pair(_name, _bit));

        return;
    }

    // find_state_bit
    //   member: returns true and writes the bit index to _out if
    // _name is registered, false otherwise.
    bool find_state_bit(
        const std::string& _name,
        unsigned&          _out
    ) const
    {
        std::size_t i;

        for (i = 0u; i < m_state_bits.size(); ++i)
        {
            if (m_state_bits[i].first == _name)
            {
                _out = m_state_bits[i].second;

                return true;
            }
        }

        return false;
    }
};

NS_END  // css
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_PARSE_PARSERS_CSS_MATCH_OPTIONS_HPP
