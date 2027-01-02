/*******************************************************************************
* djinterp [parsegen.vparse]                                             gen.hpp
*
*   The virtual parser GENERATOR: an operator family whose voperators emit and
* back-patch instructions of an OUTPUT program instead of consuming input.  A
* generation program (gen::program) runs on the same machine via a PC-driven
* driver and halts with a peg::program - generator and generated are the same
* kind of object.  Understands the full ruleset formalism: alternatives (an
* ordered-choice cascade), repetition (a CHOICE/COMMIT loop), and captures
* (MARK/CAP).  plan() linearises a ruleset into directives; emission and address
* resolution happen in the voperators.
*
* HOW TO USE
* ----------
*   Plan a ruleset into a generation program and run it on a machine; it halts
* with the PEG program the ruleset describes.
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
* path:      /inc/djinterp/modules/parsegen/cpp/vparse/gen.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.19
*                                                            revised: 2026.12.30
*******************************************************************************/

#ifndef DJINTERP_PARSEGEN_VPARSE_GEN_HPP
#define DJINTERP_PARSEGEN_VPARSE_GEN_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "./machine.hpp"  // NS_VPARSE, DOpSet
#include "./peg.hpp"      // DProgram
#include "./ruleset.hpp"  // DRuleset


NS_DJINTERP
NS_PARSEGEN
NS_VPARSE

// gen
//   namespace: the generator operator family.
namespace gen
{

// directives
//   enum: this family's private opcode space - the generation directives.
enum
{
    G_PREAMBLE = 0, G_RULE_BEGIN, G_RULE_END, G_ALT_CHOICE, G_ALT_COMMIT,
    G_EMIT_CHAR, G_EMIT_SET, G_EMIT_REF, G_EMIT_ANY, G_EMIT_MARK, G_EMIT_CAP,
    G_STAR_BEGIN, G_STAR_END, G_FINISH
};

// DGenInstr
//   struct: one generation directive plus operands.
struct DGenInstr
{
    int         m_op;
    char        m_ch  = 0;
    std::string m_text;
    int         m_tag = 0;
};

// DGenProgram
//   type: a generation program.
using DGenProgram = std::vector<DGenInstr>;

DOpSet make_ops();

DGenProgram plan(
    const DRuleset& _grammar
);

peg::DProgram generate(
    const DGenProgram& _plan,
    const DOpSet&      _ops
);

peg::DProgram compile(
    const DRuleset& _grammar
);

}  // namespace gen

NS_END  // vparse
NS_END  // parsegen
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARSEGEN_VPARSE_GEN_HPP
