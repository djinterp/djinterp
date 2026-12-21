/*******************************************************************************
* djinterp [env]                                           env_printer_options.h
*
*   The environment printer's variables and its djin, "env_printer". A
* printer is a machine whose settings are option_env variables: style picks
* a preset (text, json, markdown, csv, keyvalue), sections and select what
* the report shows, and the rest how it reads: the title, the columns'
* widths, a line's prefix, how true and false are written, and a template
* for each part of the report. Each is a variable of the printer's frame,
* by its index here (enum dj_env_printer_var), and each section is a scope,
* so cpp_features.key_width sets that section's alone.
*   The djin declares the variables once for the program. Registered, its
* variables are settings by full name, "env_printer.style", that a file, the
* environment and the command line bind; a printer made in it reads them:
*     d_env_printer_register(NULL);               // the program's registry
*     d_option_env_registry_import(d_option_env_registry(), "DJINTERP_");
*
*   On the option core's 64-bit floor, as option_env.h is.
*
* HOW TO USE
* ----------
*   env_printer.h includes this header. d_env_printer_register adds the
* djin to a registry, and d_env_printer_djin is its frame; a printer's own
* calls (env_printer.h) set its variables by name or by index.
*
* OPTIONS
* -------
*   style (text, json, markdown, csv, keyvalue), sections, select, features,
* title, show_title, show_standards, show_descriptions, key_width,
* name_width, prefix, true_text, false_text and each part's template,
* globally or in a section's scope; env_printer.<name> in a registry.
*
* CONFIGURATION
* -------------
*   cfg_env_printer.h: D_CFG_ENV_PRINTER_STYLE and _SECTIONS, the defaults.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/env/env_printer_options.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.21
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE VARIABLES
    -------------
    1.  Its variables
         1.  dj_env_style
         2.  dj_env_features
         3.  dj_env_template
         4.  dj_env_printer_var
         5.  D_ENV_PRINTER_ENV_PREFIX
2.  THE DJIN
    --------
    1.  The djin
*/

#ifndef DJINTERP_ENV_PRINTER_OPTIONS_H
#define DJINTERP_ENV_PRINTER_OPTIONS_H 1

// djinterp
#include "../c/djinterp.h"                    // framework root
#include "../c/option/option_env_registry.h"  // the djin's registry
// re_std
#include "../../re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64

#if RE_STD_HAS_INT64


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  THE VARIABLES
//==============================================================================

// 1.1    Its variables
//------------------------------------------------------------------------------
// 1.1.1
// dj_env_style
//   enum: the presets: the values of the `style` variable, by name.
enum dj_env_style
{
    D_ENV_STYLE_TEXT     = 0,  // "text": aligned lines, for people
    D_ENV_STYLE_JSON     = 1,  // "json": one object, a member per section
    D_ENV_STYLE_MARKDOWN = 2,  // "markdown": a table per section
    D_ENV_STYLE_CSV      = 3,  // "csv": a row per item, with a header
    D_ENV_STYLE_KEYVALUE = 4,  // "keyvalue": section.name=value lines
    D_ENV_STYLE_COUNT    = 5
};

// 1.1.2
// dj_env_features
//   enum: the values of the `features` variable: which C++ features show.
enum dj_env_features
{
    D_ENV_FEATURES_ALL         = 0,  // "all"
    D_ENV_FEATURES_SUPPORTED   = 1,  // "supported": a value that is not 0
    D_ENV_FEATURES_UNSUPPORTED = 2   // "unsupported"
};

// 1.1.3
// dj_env_template
//   enum: the parts of a report a template prints, in the order of their
// variables. A part's variable unset, or null, uses the style's template.
enum dj_env_template
{
    D_ENV_TEMPLATE_REPORT_BEGIN      = 0,  // once, first
    D_ENV_TEMPLATE_REPORT_END        = 1,  // once, last
    D_ENV_TEMPLATE_SECTION_BEGIN     = 2,  // before a shown section's items
    D_ENV_TEMPLATE_SECTION_END       = 3,  // after them
    D_ENV_TEMPLATE_SECTION_SEPARATOR = 4,  // between two shown sections
    D_ENV_TEMPLATE_ENTRY             = 5,  // an entry
    D_ENV_TEMPLATE_FEATURE           = 6,  // a C++ feature
    D_ENV_TEMPLATE_NOTE              = 7,  // a section's note
    D_ENV_TEMPLATE_ITEM_SEPARATOR    = 8,  // between two shown items
    D_ENV_TEMPLATE_COUNT             = 9
};

// 1.1.4
// dj_env_printer_var
//   enum: the printer's variables, by index, in its schema's order. Their
// names are the enumerators' lower-cased tails: D_ENV_PRINTER_KEY_WIDTH is
// "key_width". A program's own variables follow D_ENV_PRINTER_VARS.
enum dj_env_printer_var
{
    D_ENV_PRINTER_STYLE             = 0,   // choice: text, json, markdown,
                                           // csv, keyvalue
    D_ENV_PRINTER_SECTIONS          = 1,   // flags: the section slugs, core,
                                           // cpp, all
    D_ENV_PRINTER_SELECT            = 2,   // text: path rules
    D_ENV_PRINTER_FEATURES          = 3,   // choice: all, supported,
                                           // unsupported
    D_ENV_PRINTER_TITLE             = 4,   // text: the report's title
    D_ENV_PRINTER_SHOW_TITLE        = 5,   // bool
    D_ENV_PRINTER_SHOW_STANDARDS    = 6,   // bool: a feature's standard
    D_ENV_PRINTER_SHOW_DESCRIPTIONS = 7,   // bool: a feature's description
    D_ENV_PRINTER_KEY_WIDTH         = 8,   // int: an entry's label column;
                                           // 0 fits the section's longest
    D_ENV_PRINTER_NAME_WIDTH        = 9,   // int: a feature's name column;
                                           // 0 fits the longest
    D_ENV_PRINTER_PREFIX            = 10,  // text: at the start of each line
    D_ENV_PRINTER_TRUE_TEXT         = 11,  // text: how text styles say true
    D_ENV_PRINTER_FALSE_TEXT        = 12,  // text: and false
    D_ENV_PRINTER_REPORT_BEGIN      = 13,  // text: the templates, in
    D_ENV_PRINTER_REPORT_END        = 14,  // enum dj_env_template's order
    D_ENV_PRINTER_SECTION_BEGIN     = 15,
    D_ENV_PRINTER_SECTION_END       = 16,
    D_ENV_PRINTER_SECTION_SEPARATOR = 17,
    D_ENV_PRINTER_ENTRY             = 18,
    D_ENV_PRINTER_FEATURE           = 19,
    D_ENV_PRINTER_NOTE              = 20,
    D_ENV_PRINTER_ITEM_SEPARATOR    = 21,
    D_ENV_PRINTER_VARS              = 22
};

// 1.1.5
// D_ENV_PRINTER_ENV_PREFIX
//   constant: the prefix d_env_printer_import is usually given: the printer's
// variables then read from DJINTERP_ENV_PRINTER_STYLE and its kin.
#define D_ENV_PRINTER_ENV_PREFIX  "DJINTERP_ENV_PRINTER_"


//==============================================================================
// 2.  THE DJIN
//==============================================================================

// 2.1    The djin
//------------------------------------------------------------------------------
//   the frame "env_printer": the printer's variables and the sections' scopes,
// declared once for the whole program, and the bindings every printer made in
// it reads. In a registry its variables are settings by full name -
// "env_printer.style", "env_printer.cpp_features.key_width" - that a file,
// the environment and the command line bind, each from its source. It is
// written by one thread at a time, as the registry is: configure it before
// the program starts its threads; then any number of printers made in it may
// print at once, each printer in one thread at a time.

/**
 * @brief The printer's djin: static, and ready before the program runs.
 *
 * @return its frame; never null.
 */
struct dj_option_env*
d_env_printer_djin(void);

/**
 * @brief Registers the djin in a registry, so the registry reaches its
 *        settings by full name.
 *
 * @note Registering makes the djin the registry root's child, which a frame
 *       with children cannot become: register it before making a printer in
 *       it.
 *
 * @param[in,out] _registry  the registry; null for the program's.
 * @return as d_option_env_registry_add.
 */
struct dj_option_result
d_env_printer_register(
    struct dj_option_env_registry* _registry
);

D_EXTERN_C_END

#endif  // RE_STD_HAS_INT64


#endif  // DJINTERP_ENV_PRINTER_OPTIONS_H
