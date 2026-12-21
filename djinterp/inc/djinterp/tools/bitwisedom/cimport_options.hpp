/*******************************************************************************
* djinterp [tools]                                           cimport_options.hpp
*
* The C importer's options: how code is read, and what to call the sheet it
* becomes.
*   import_code (cimport.hpp) reads code at a language level and a data model,
* the two its value widths and its conditionals depend on, and names the sheet
* it makes from a title and a file name. Those four live here, in a file of
* their own, as a header's options do when other code fills them in:
* bitwisedom's command line and its window do.
*
* HOW TO USE
* ----------
*   Make a DImportOptions, change what differs from its defaults - C99, the
* host's data model, the sheet "imported" written as imported.h - and pass it
* to import_code.
*
* OPTIONS
* -------
*   DImportOptions: the level the code is read at, the data model, and the title
* and file name of the sheet it becomes.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 the file is empty rather
* than an error (D_ENV_LANG_IS_CPP17_OR_HIGHER), as every header of bitwisedom's
* is.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/tools/bitwisedom/cimport_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TOOLS_BITWISEDOM_CIMPORT_OPTIONS_HPP
#define DJINTERP_TOOLS_BITWISEDOM_CIMPORT_OPTIONS_HPP 1

// FLOOR: below C++17 this file is empty, rather than an error.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <string>  // std::string
// djinterp
#include "../../cpp/djinterp.hpp"  // framework root
// bitwisedom
#include "./sheet.hpp"  // DStandard, DDataModel, host_data_model


namespace bitwisedom
{

// DImportOptions
//   struct: how to read the code, and what to call the sheet it becomes.
struct DImportOptions
{
    DStandard  level = DStandard::c99;
    DDataModel model = host_data_model();

    std::string title;      // empty: "imported"
    std::string file_name;  // the header the sheet writes; empty: title.h
};

}  // namespace bitwisedom

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_TOOLS_BITWISEDOM_CIMPORT_OPTIONS_HPP
