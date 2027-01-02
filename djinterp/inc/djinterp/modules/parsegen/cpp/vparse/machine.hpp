/*******************************************************************************
* djinterp [parsegen.vparse]                                         machine.hpp
*
*   The operator-agnostic substrate for the vparse virtual parsing machine: the
* shared run-state (`DMachine`), the type-erased operator and its per-family
* registry (`DOpSet`), and the C++20 `Voperator` concept.  The substrate knows
* no opcode and no family; operator families (peg, lr, gen) attach private
* per-run state - including their cursor, where they have one - through
* `DMachine::ext`.  Runtime dispatch is deliberately not lifted to compile time
* (carrier.hpp D5): the meta floor is used where structure is static, not on the
* VM core.
*
* HOW TO USE
* ----------
*   Declare a DMachine and a DOpSet for an operator family, register its
* operators, and let the family's driver run.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/parsegen/cpp/vparse/machine.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.19
*                                                            revised: 2026.12.30
*******************************************************************************/

#ifndef DJINTERP_PARSEGEN_VPARSE_MACHINE_HPP
#define DJINTERP_PARSEGEN_VPARSE_MACHINE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <functional>     // std::function
#include <string>         // std::string
#include <unordered_map>  // std::unordered_map
#include <utility>        // std::move
#include <vector>         // std::vector
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../parsegen.hpp"               // NS_PARSEGEN

#ifndef D_KEYWORD_VPARSE
    #define D_KEYWORD_VPARSE            vparse
#endif  // D_KEYWORD_VPARSE
#ifndef NS_VPARSE
    #define NS_VPARSE                   D_NAMESPACE(D_KEYWORD_VPARSE)
#endif  // NS_VPARSE

NS_DJINTERP
NS_PARSEGEN
NS_VPARSE

// DMachine
//   struct: the operator-agnostic run-state - dispatch/run control only.  The
// cursor lives in a family's private state (peg threads a parse_state), not
// here, which is what keeps the substrate agnostic.
struct DMachine
{
    using input_type = char;

    long                      m_steps      = 0;
    bool                      m_halted     = false;
    bool                      m_ok         = false;
    std::string               m_error;
    std::vector<std::string>* m_trace      = nullptr;
    long                      m_step_limit = 100000;
    void*                     m_ext        = nullptr;   // active family's state
};

// voperator
//   type: a type-erased parsing operator - an effect on the machine.
using DVoperator = std::function<void(DMachine&)>;

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS

    // Voperator
    //   concept: any type invocable as void(machine&).  PascalCase per the
    // project's concept naming convention (cf. carrier.hpp's Carrier).
    template<typename Op>
    concept Voperator = requires(Op _op, DMachine& _m)
    {
        _op(_m);
    };

#endif

// DOpSet
//   struct: a per-family registry mapping an opcode to its voperator and a
// display name.  The engine dispatches purely through this map, which is what
// makes the machine operator-agnostic; opcode spaces are family-private.
struct DOpSet
{
    std::unordered_map<int, DVoperator>   m_handlers;
    std::unordered_map<int, std::string> m_names;

    // def
    //   function: register voperator `_fn` under opcode `_code`.
    void def(
        int         _code,
        std::string _name,
        DVoperator  _fn
    )
    {
        m_handlers[_code] = std::move(_fn);
        m_names[_code]    = std::move(_name);

        return;
    }

    // find
    //   accessor: the voperator for `_code`, or nullptr.
    const DVoperator* find(
        int _code
    ) const
    {
        auto it = m_handlers.find(_code);

        return (it == m_handlers.end()) ? nullptr : &it->second;
    }

    // name
    //   accessor: the display name for `_code`, or "?".
    std::string name(
        int _code
    ) const
    {
        auto it = m_names.find(_code);

        return (it == m_names.end()) ? std::string("?") : it->second;
    }
};

NS_END  // vparse
NS_END  // parsegen
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARSEGEN_VPARSE_MACHINE_HPP
