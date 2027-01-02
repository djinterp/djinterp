/*******************************************************************************
* djinterp [tools]                                                         dss.h
*
* DSS front end:
*   Parses the declarative subset of djinterp-dss.peg - at-rules, style rules,
* selectors and declarations - into an index-addressed tree.  Statements,
* expressions and calc() are not accepted here; a sheet that needs them needs
* the awk side of the grammar and is rejected with a located error.
*   Every node is a fixed-size record in a flat array and every reference is a
* uint32_t index, so the whole sheet is three allocations and may be walked
* without chasing pointers.  Identifiers are interned, which makes selector
* matching an integer compare rather than a strcmp.
*   There is no cascade and no specificity: rules are held in source order and
* the first match wins, as the grammar's committed ordered choice requires.
*
* HOW TO USE
* ----------
*   A sheet is parsed, bound to the symbol table its nodes are named in, then
* read rule by rule:
*     struct dj_dss_sheet* s = d_dss_parse(text, length, &error);
*     d_dss_bind(s, symbols);
*     for (i = 0; i < d_dss_rule_count(s); ++i)
*         rule = d_dss_rule_at(s, i);
*     d_dss_free(s);
*
* OPTIONS
* -------
*   The dialect, in the dj_dss_options d_dss_parse_ex takes: D_DSS_DIALECT_DSS,
* djinterp's, or D_DSS_DIALECT_CSS. d_dss_parse reads DSS.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/tools/dawk/dss.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.20
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES AND CONSTANTS
    -------------------
    1.  Constants
         1.  D_DSS_NO_INDEX
    2.  Enumerations
         1.  dj_dss_simple_kind
         2.  dj_dss_combinator
         3.  dj_dss_pseudo
         4.  dj_dss_dialect
         5.  dj_dss_attr_op
         6.  dj_dss_value_kind
    3.  Records
         1.  dj_dss_simple
         2.  dj_dss_compound
         3.  dj_dss_step
         4.  dj_dss_selector
         5.  dj_dss_value
         6.  dj_dss_declaration
         7.  dj_dss_rule
         8.  dj_dss_at_rule
         9.  dj_dss_error
         10. dj_dss_warning
    4.  Opaque types
         1.  dj_dss_sheet
    5.  Options
         1.  dj_dss_options
2.  OPERATIONS
    ----------
    1.  Parsing
    2.  Inspection
    3.  Text
*/

#ifndef DJINTERP_TOOLS_DAWK_DSS_H
#define DJINTERP_TOOLS_DAWK_DSS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint32_t, uint8_t


// forward declarations
struct dj_text_intern;


//==============================================================================
// 1.  TYPES AND CONSTANTS
//==============================================================================

// 1.1    Constants
//------------------------------------------------------------------------------
// 1.1.1
// D_DSS_NO_INDEX
//   constant: the index reported for an absent reference.  Zero is a valid
// index into every array, so absence needs a value of its own.
#define D_DSS_NO_INDEX ((uint32_t)-1)

// 1.2    Enumerations
//------------------------------------------------------------------------------
// 1.2.1
// dj_dss_simple_kind
//   enum: which variant of simple selector a record holds.
enum dj_dss_simple_kind
{
    D_DSS_SIMPLE_UNIVERSAL = 0,   // *
    D_DSS_SIMPLE_TYPE,            // banner
    D_DSS_SIMPLE_CLASS,           // .open
    D_DSS_SIMPLE_ATTRIBUTE,       // [name=created]
    D_DSS_SIMPLE_PSEUDO_CLASS,    // :first-child
    D_DSS_SIMPLE_PSEUDO_ELEMENT   // ::before
};

// 1.2.2
// dj_dss_combinator
//   enum: how a step joins to the compound before it.  The general sibling
// combinator is spelled `...` rather than `~`, which awk keeps for regex
// match.
enum dj_dss_combinator
{
    D_DSS_COMBINATOR_DESCENDANT = 0,  // whitespace
    D_DSS_COMBINATOR_CHILD,           // >
    D_DSS_COMBINATOR_ADJACENT,        // +
    D_DSS_COMBINATOR_SIBLING          // ...
};

// 1.2.3
// dj_dss_pseudo
//   enum: the pseudo-classes the matcher knows, as a selector's simple
// records them once at parse; UNKNOWN for none, or one the matcher lacks.
enum dj_dss_pseudo
{
    D_DSS_PSEUDO_UNKNOWN = 0,  // no pseudo-class, or one the matcher lacks
    D_DSS_PSEUDO_FIRST_CHILD,
    D_DSS_PSEUDO_LAST_CHILD,
    D_DSS_PSEUDO_ONLY_CHILD,
    D_DSS_PSEUDO_FIRST_OF_TYPE,
    D_DSS_PSEUDO_LAST_OF_TYPE,
    D_DSS_PSEUDO_NTH_CHILD,
    D_DSS_PSEUDO_NTH_LAST_CHILD,
    D_DSS_PSEUDO_NOT,
    D_DSS_PSEUDO_IS,
    D_DSS_PSEUDO_HAS
};

// 1.2.4
// dj_dss_dialect
//   enum: the syntax a sheet is written in.  DSS is CSS respelled for awk:
// `#` comments, `...` for the sibling combinator (awk keeps `~` for regex),
// `==` and numeric attribute comparisons, and `!name` flags.  CSS is the
// standard's own: `/* */` comments, `~`, and only `!important`.
enum dj_dss_dialect
{
    D_DSS_DIALECT_DSS = 0,
    D_DSS_DIALECT_CSS
};

// 1.2.5
// dj_dss_attr_op
//   enum: the comparison an attribute selector performs.  The numeric four
// are the ones CSS lacks and the guide's rules need, e.g. [size>=4k].
enum dj_dss_attr_op
{
    D_DSS_ATTR_PRESENCE = 0,  // [attr]
    D_DSS_ATTR_EQUAL,         // [attr=v]  /  [attr==v]
    D_DSS_ATTR_NOT_EQUAL,     // [attr!=v]
    D_DSS_ATTR_PREFIX,        // [attr^=v]
    D_DSS_ATTR_SUFFIX,        // [attr$=v]
    D_DSS_ATTR_SUBSTRING,     // [attr*=v]
    D_DSS_ATTR_WORD,          // [attr~=v]
    D_DSS_ATTR_LANG,          // [attr|=v]
    D_DSS_ATTR_LESS,          // [attr<v]
    D_DSS_ATTR_LESS_EQUAL,    // [attr<=v]
    D_DSS_ATTR_GREATER,       // [attr>v]
    D_DSS_ATTR_GREATER_EQUAL  // [attr>=v]
};

// 1.2.6
// dj_dss_value_kind
//   enum: which variant of declaration value a record holds.
enum dj_dss_value_kind
{
    D_DSS_VALUE_IDENT = 0,  // one-per-line
    D_DSS_VALUE_STRING,     // "TBA"
    D_DSS_VALUE_NUMBER,     // 80  /  4k
    D_DSS_VALUE_FUNCTION,   // date("YYYY.MM.DD")
    D_DSS_VALUE_COMMA,      // a separator inside a value list
    D_DSS_VALUE_FLAG        // !fixable
};

// 1.3    Records
//------------------------------------------------------------------------------
// 1.3.1
// dj_dss_simple
//   struct: one atomic selector predicate.  Only the fields relevant to
// `kind` carry meaning; the rest hold their defaults.
struct dj_dss_simple
{
    uint8_t   kind;        // dj_dss_simple_kind
    uint8_t   op;          // dj_dss_attr_op, for attributes
    bool      numeric;     // the attribute value parsed as a number
    uint32_t  name;        // interned: type, class, attribute or pseudo name
    uint32_t  value;       // interned: the attribute value, or NO_INDEX
    double    number;      // the attribute value as a number, when numeric
    uint32_t  first_argument;  // :not :is :has - a contiguous run of
    uint32_t  argument_count;  // selectors; zero for any other simple
    int32_t   nth_a;           // :nth-child(An+B) and :nth-last-child
    int32_t   nth_b;
    uint8_t   pseudo;          // dj_dss_pseudo, resolved once at parse
    bool      looks;           // :has, or holds one: it may walk far
    uint32_t  symbol;          // the name in the bound symbol table, or
                               // NO_INDEX until d_dss_bind
};

// 1.3.2
// dj_dss_compound
//   struct: simple selectors fused with no whitespace between them.
struct dj_dss_compound
{
    uint32_t  first_simple;
    uint32_t  simple_count;
};

// 1.3.3
// dj_dss_step
//   struct: a combinator and the compound it introduces.
struct dj_dss_step
{
    uint8_t   combinator;  // dj_dss_combinator
    uint32_t  compound;
};

// 1.3.4
// dj_dss_selector
//   struct: a chain of compounds.  The head has no preceding combinator.
struct dj_dss_selector
{
    uint32_t  head;
    uint32_t  first_step;
    uint32_t  step_count;
    uint8_t   leading;     // dj_dss_combinator joining a relative selector,
                           // one inside :has(), to its anchor
    uint32_t  specificity; // CSS specificity, packed (a << 20) | (b << 10) | c
};

// 1.3.5
// dj_dss_value
//   struct: one term of a declaration value.  Function arguments are a
// contiguous run of further values, so the record stays fixed-size.
struct dj_dss_value
{
    uint8_t   kind;        // dj_dss_value_kind
    uint32_t  text;        // interned: ident, string body or function name
    double    number;      // the numeric value, for numbers
    uint32_t  first_arg;
    uint32_t  arg_count;
};

// 1.3.6
// dj_dss_declaration
//   struct: a property and its value terms.  The line is kept so that a
// report can name the sheet position that produced it.
struct dj_dss_declaration
{
    uint32_t  property;    // interned
    uint32_t  first_value;
    uint32_t  value_count;
    uint32_t  line;
    uint32_t  symbol;      // the property in the bound symbol table, or
                           // NO_INDEX until d_dss_bind
};

// 1.3.7
// dj_dss_rule
//   struct: a selector list and the declarations it carries.
struct dj_dss_rule
{
    uint32_t  first_selector;
    uint32_t  selector_count;
    uint32_t  first_declaration;
    uint32_t  declaration_count;
    uint32_t  line;
    uint32_t  layer;       // cascade layer rank; 0 unless layers are in force
};

// 1.3.8
// dj_dss_at_rule
//   struct: an at-rule.  A block body is parsed as declarations, which is
// what @table rows are; a prelude is kept as interned text for the host to
// interpret.
struct dj_dss_at_rule
{
    uint32_t  name;        // interned, without the leading @
    uint32_t  prelude;     // interned, or NO_INDEX
    bool      has_block;
    uint32_t  first_declaration;
    uint32_t  declaration_count;
    uint32_t  line;
};

// 1.3.9
// dj_dss_error
//   struct: where parsing stopped and why.  A zero line means no error.
struct dj_dss_error
{
    uint32_t     line;
    uint32_t     column;
    const char*  message;
};

// 1.3.10
// dj_dss_warning
//   struct: something the parser accepted but that is almost never meant.
// The message is a static string.
struct dj_dss_warning
{
    uint32_t     line;
    uint32_t     column;
    const char*  message;
};

// 1.4    Opaque types
//------------------------------------------------------------------------------
// 1.4.1
// dj_dss_sheet
//   struct: a parsed stylesheet.  Owns its arrays and its intern table.
struct dj_dss_sheet;

// 1.5    Options
//------------------------------------------------------------------------------
// 1.5.1
// dj_dss_options
//   struct: how to parse.  A NULL options pointer is the DSS dialect.
struct dj_dss_options
{
    uint8_t  dialect;  // dj_dss_dialect
};


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Parsing
//------------------------------------------------------------------------------
/**
 * @brief Parses a sheet in the DSS dialect, as d_dss_parse_ex does with no
 *        options.
 *
 * @param[in]  _text       the text.
 * @param[in]  _length     the length of `_text`, in bytes.
 * @param[out] _out_error  receives where and why the parse failed.
 * @return the sheet; NULL when it does not parse.
 */
struct dj_dss_sheet*
d_dss_parse(
    const char*          _text,
    size_t               _length,
    struct dj_dss_error* _out_error
);

/**
 * @brief Parses a sheet in a chosen dialect.
 *
 * @param[in]  _text       the sheet's text; need not be terminated.
 * @param[in]  _length     its length.
 * @param[in]  _options    the dialect; `NULL` is DSS.
 * @param[out] _out_error  receives the first error; may be `NULL`.
 * @return the sheet, or `NULL` on the first syntax error.
 */
struct dj_dss_sheet*
d_dss_parse_ex(
    const char*                  _text,
    size_t                       _length,
    const struct dj_dss_options* _options,
    struct dj_dss_error*         _out_error
);

/**
 * @brief Names every type, attribute, pseudo-class and property of a sheet in
 *        a shared symbol table.
 *
 * @note Bind the sheet to the table its trees use (d_node_tree_new_shared) and
 *       the matcher compares names as integers; unbound, it compares text.
 *
 * @param[in,out] _sheet    the sheet.
 * @param[in,out] _symbols  the table; the sheet borrows it.
 * @return `true` on success, `false` if the table could not grow.
 */
bool
d_dss_bind(
    struct dj_dss_sheet*   _sheet,
    struct dj_text_intern* _symbols
);

/**
 * @brief The symbol table a sheet names things in.
 *
 * @param[in] _sheet  the sheet.
 * @return the table; NULL for a missing sheet.
 */
struct dj_text_intern*
d_dss_symbols(
    const struct dj_dss_sheet* _sheet
);

/**
 * @brief Releases a sheet and everything it owns.
 *
 * @param[in,out] _sheet  the sheet; NULL is accepted.
 */
void
d_dss_free(
    struct dj_dss_sheet* _sheet
);

// what the parser accepted but warns about; see dj_dss_warning
/**
 * @brief How many warnings a parse recorded: what it accepted but warns about.
 *
 * @param[in] _sheet  the sheet.
 * @return the count; 0 for a missing sheet.
 */
size_t
d_dss_warning_count(
    const struct dj_dss_sheet* _sheet
);

/**
 * @brief One recorded warning, by index.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _at     the warning's index.
 * @return the warning; NULL past the end.
 */
const struct dj_dss_warning*
d_dss_warning_at(
    const struct dj_dss_sheet* _sheet,
    size_t                     _at
);

// 2.2    Inspection
//------------------------------------------------------------------------------
/**
 * @brief How many style rules a sheet holds.
 *
 * @param[in] _sheet  the sheet.
 * @return the count; 0 for a missing sheet.
 */
size_t
d_dss_rule_count(
    const struct dj_dss_sheet* _sheet
);

/**
 * @brief A style rule, by index.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _at     the rule's index.
 * @return the rule; NULL past the end, or for a missing sheet.
 */
const struct dj_dss_rule*
d_dss_rule_at(
    const struct dj_dss_sheet* _sheet,
    size_t                     _at
);

/**
 * @brief How many at-rules a sheet holds.
 *
 * @param[in] _sheet  the sheet.
 * @return the count; 0 for a missing sheet.
 */
size_t
d_dss_at_rule_count(
    const struct dj_dss_sheet* _sheet
);

/**
 * @brief An at-rule, by index.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _at     the at-rule's index.
 * @return the at-rule; NULL past the end, or for a missing sheet.
 */
const struct dj_dss_at_rule*
d_dss_at_rule_at(
    const struct dj_dss_sheet* _sheet,
    size_t                     _at
);

/**
 * @brief A selector, by index.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _at     the selector's index.
 * @return the selector; NULL past the end, or for a missing sheet.
 */
const struct dj_dss_selector*
d_dss_selector_at(
    const struct dj_dss_sheet* _sheet,
    uint32_t                   _at
);

/**
 * @brief A compound selector, by index.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _at     the compound's index.
 * @return the compound; NULL past the end, or for a missing sheet.
 */
const struct dj_dss_compound*
d_dss_compound_at(
    const struct dj_dss_sheet* _sheet,
    uint32_t                   _at
);

/**
 * @brief A selector's step, by index.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _at     the step's index.
 * @return the step; NULL past the end, or for a missing sheet.
 */
const struct dj_dss_step*
d_dss_step_at(
    const struct dj_dss_sheet* _sheet,
    uint32_t                   _at
);

/**
 * @brief A simple selector, by index.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _at     the simple selector's index.
 * @return the simple selector; NULL past the end, or for a missing sheet.
 */
const struct dj_dss_simple*
d_dss_simple_at(
    const struct dj_dss_sheet* _sheet,
    uint32_t                   _at
);

/**
 * @brief A declaration, by index.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _at     the declaration's index.
 * @return the declaration; NULL past the end, or for a missing sheet.
 */
const struct dj_dss_declaration*
d_dss_declaration_at(
    const struct dj_dss_sheet* _sheet,
    uint32_t                   _at
);

/**
 * @brief A declaration's value, by index.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _at     the value's index.
 * @return the value; NULL past the end, or for a missing sheet.
 */
const struct dj_dss_value*
d_dss_value_at(
    const struct dj_dss_sheet* _sheet,
    uint32_t                   _at
);

/**
 * @brief Sets a rule's cascade layer rank; higher ranks win.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _at     the rule's index.
 * @param[in] _layer  the rank.
 * @return true when set; false for a missing sheet or a rule past the end.
 */
bool
d_dss_set_rule_layer(
    struct dj_dss_sheet* _sheet,
    size_t               _at,
    uint32_t             _layer
);

/**
 * @brief Whether one rule beats another for a property both declare: the higher
 *        layer wins, and within a layer the earlier rule does.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _a      the one rule's index.
 * @param[in] _b      the other's.
 * @return true when `_a` beats `_b`; false otherwise.
 */
bool
d_dss_outranks(
    const struct dj_dss_sheet* _sheet,
    size_t                     _a,
    size_t                     _b
);

// 2.3    Text
//------------------------------------------------------------------------------
/**
 * @brief A sheet's text, by its id.
 *
 * @param[in] _sheet  the sheet.
 * @param[in] _id     the text's id.
 * @return the text; "" for a missing sheet.
 */
const char*
d_dss_text(
    const struct dj_dss_sheet* _sheet,
    uint32_t                   _id
);


#endif  // DJINTERP_TOOLS_DAWK_DSS_H
