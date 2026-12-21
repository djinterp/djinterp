/*******************************************************************************
* djinterp [tools]                                                  examples.hpp
*
* Built-in example sheets, for the File menu and the tests.
*   Eighteen words of one to eight bytes, dense and sparse, signed and not:
* registers and hardware, formats and encodings, and the flag words and
* codes of POSIX, Windows, macOS, Linux and FreeBSD - the last four with
* the values of the headers they come from, which the tests compare against
* those headers wherever the build has them. A PCI function's configuration
* header, 512 bits, wider than any integer. And two large ones, kept as
* JSON in examples/large and built in: every HRESULT winerror.h defines,
* 1,376 codes, and ten of CPUID's feature registers, 320 bits.
*
* HOW TO USE
* ----------
*   example_names and example_list say what there is; make_example builds one by
* its name, as `example:NAME` operands name it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The large examples are built in from
* examples/large by the build (EmbedExamples.cmake). None of its own. Below
* C++17 the file is empty rather than an error (D_ENV_LANG_IS_CPP17_OR_HIGHER),
* as every header of bitwisedom's is.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/tools/bitwisedom/examples.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.04
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TOOLS_BITWISEDOM_EXAMPLES_HPP
#define DJINTERP_TOOLS_BITWISEDOM_EXAMPLES_HPP 1

// FLOOR: below C++17 this file is empty, rather than an error.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "../../cpp/djinterp.hpp"  // framework root
// bitwisedom
#include "./sheet.hpp"  // DSheet


namespace bitwisedom
{

// DExampleInfo
//   struct: one built-in example: its name, the title the File menu shows,
// the shelf it sits on there, and its width in bits.
struct DExampleInfo
{
    std::string name;
    std::string title;
    std::string shelf;
    int         width = 0;
};

/**
 * @brief Lists every example, in order: each one's description, with the width
 *        its sheet has; made the first time it is asked for.
 *
 * @return the list.
 */
D_NODISCARD
const std::vector<DExampleInfo>&
example_list();

/**
 * @brief Lists the examples' names, in the list's order.
 *
 * @return the names.
 */
D_NODISCARD
std::vector<std::string>
example_names();

/**
 * @brief Makes an example's sheet afresh.
 *
 * @param[in] _name  the example's name.
 * @return the sheet; uart_cr's for a name no example has.
 */
D_NODISCARD
DSheet
make_example(
    const std::string& _name
);

}  // namespace bitwisedom

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TOOLS_BITWISEDOM_EXAMPLES_HPP
