/*******************************************************************************
* djinterp [parse.mdoc]                                                   mdoc.c
*
* The mdoc reader: definitions for mdoc.h, its storage, its tables of macros
* and requests, and the walk that gives the events.
*   THE EVENTS. The first call reads the page into nodes (mdoc_macro.c, over
* the lines and escapes of mdoc_roff.c); each call after gives one event,
* walking the nodes depth first. The walk stands at one node, and knows
* whether the next event enters it or leaves it.
*   STORAGE. Chunks, newest first. A reader given storage takes from it alone;
* one without takes chunks from the heap, each twice the last, where the
* build allows. Nothing is given back before the reader is released.
*   THE TABLES. One row per mdoc(7) macro, in the order of the enumeration:
* its class, whether it may be called and whether its line calls others, as
* mdoc(7)'s MACRO SYNTAX tables give them, how many words an in-line macro
* takes, and the macro that closes an explicit block or that a closing macro
* closes. roff(7)'s requests are a sorted list of names.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/parse/c/mdoc/mdoc.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../../inc/djinterp/modules/parse/c/mdoc/mdoc.h"  // corresponding header
// std
#include <string.h>  // memcmp, memcpy, memset, strlen
#if (D_INTERNAL_PARSE_MDOC_HEAP == 1)
#include <stdlib.h>  // free, malloc
#endif
// djinterp
#include "./mdoc_internal.h"  // the nodes, the parser, the shared functions


//==============================================================================
// 1.  THE CODE TABLE
//==============================================================================

// D_INTERNAL_MD_MODULE_d_internal_m
//   macro: 1 for the one module an mdoc row may name.
#define D_INTERNAL_MD_MODULE_d_internal_m  1
// D_INTERNAL_MD_CODE_<name>
//   macro: the code constant a row's name names, so that a row's number is
// held to its constant.
#define D_INTERNAL_MD_CODE_utf8         D_PARSE_MDOC_DIAG_UTF8
#define D_INTERNAL_MD_CODE_nul          D_PARSE_MDOC_DIAG_NUL
#define D_INTERNAL_MD_CODE_too_deep     D_PARSE_MDOC_DIAG_TOO_DEEP
#define D_INTERNAL_MD_CODE_too_large    D_PARSE_MDOC_DIAG_TOO_LARGE
#define D_INTERNAL_MD_CODE_storage      D_PARSE_MDOC_DIAG_STORAGE
#define D_INTERNAL_MD_CODE_unknown      D_PARSE_MDOC_DIAG_UNKNOWN
#define D_INTERNAL_MD_CODE_escape       D_PARSE_MDOC_DIAG_ESCAPE
#define D_INTERNAL_MD_CODE_unsupported  D_PARSE_MDOC_DIAG_UNSUPPORTED
#define D_INTERNAL_MD_CODE_stray        D_PARSE_MDOC_DIAG_STRAY
#define D_INTERNAL_MD_CODE_unclosed     D_PARSE_MDOC_DIAG_UNCLOSED
#define D_INTERNAL_MD_CODE_broken       D_PARSE_MDOC_DIAG_BROKEN
#define D_INTERNAL_MD_CODE_misplaced    D_PARSE_MDOC_DIAG_MISPLACED
#define D_INTERNAL_MD_CODE_defaulted    D_PARSE_MDOC_DIAG_DEFAULTED
#define D_INTERNAL_MD_CODE_ignored      D_PARSE_MDOC_DIAG_IGNORED
#define D_INTERNAL_MD_CODE_quote        D_PARSE_MDOC_DIAG_QUOTE
#define D_INTERNAL_MD_CODE_blank        D_PARSE_MDOC_DIAG_BLANK
#define D_INTERNAL_MD_CODE_undefined    D_PARSE_MDOC_DIAG_UNDEFINED
#define D_INTERNAL_MD_CODE_outside      D_PARSE_MDOC_DIAG_OUTSIDE
#define D_INTERNAL_MD_CODE_opened       D_PARSE_MDOC_DIAG_OPENED
#define D_INTERNAL_MD_CODE_empty        D_PARSE_MDOC_DIAG_EMPTY

// D_INTERNAL_MD_CODE_HOLDS
//   macro: a row's check: it names this table's module and stands at its
// constant's value.
#define D_INTERNAL_MD_CODE_HOLDS(_module, _number, _name, _class, _grade,     \
                                 _template, _facts)                           \
    && (D_INTERNAL_MD_MODULE_##_module)                                       \
    && ((_number) == (int)D_INTERNAL_MD_CODE_##_name)
// D_INTERNAL_MD_CODE_COUNT
//   macro: a row's part of the table's count: one.
#define D_INTERNAL_MD_CODE_COUNT(_module, _number, _name, _class, _grade,     \
                                 _template, _facts)                           \
    + 1

D_STATIC_ASSERT( (1 D_PARSE_MDOC_CODES(D_INTERNAL_MD_CODE_HOLDS,
                                       d_internal_m)),
                 "each row writes m, numbered as its constant" );
D_STATIC_ASSERT( ( (0 D_PARSE_MDOC_CODES(D_INTERNAL_MD_CODE_COUNT,
                                         d_internal_m)) ==
                   ((int)D_PARSE_MDOC_DIAG_EMPTY + 1) ),
                 "the code table has a row for each code" );

#if (D_INTERNAL_PARSE_DIAG_TEXT == 1)

// D_INTERNAL_MD_PATTERN_ROW
//   macro: a row's template, as a case of the switch over its code.
#define D_INTERNAL_MD_PATTERN_ROW(_module, _number, _name, _class, _grade,    \
                                  _template, _facts)                          \
    case (_number): return (_template);

/**
 * @brief The template a code's row of parse.mdoc's table gives.
 *
 * @param[in] _code  the code.
 * @return the template, or NULL for a code with no row.
 */
static
const char*
d_internal_md_pattern(
    uint16_t _code
)
{
    // each code's row gives its template
    switch (_code)
    {
        D_PARSE_MDOC_CODES(D_INTERNAL_MD_PATTERN_ROW,
                           d_internal_m)
        default:
            return NULL;
    }
}

#else

/**
 * @brief With no text carried, no template is kept, so every code has none.
 *
 * @param[in] _code  the code.
 * @return NULL.
 */
static
const char*
d_internal_md_pattern(
    uint16_t _code
)
{
    // no text is carried, so no template is kept
    (void)_code;

    return NULL;
}

#endif  // D_INTERNAL_PARSE_DIAG_TEXT


//==============================================================================
// 2.  THE MACRO TABLE
//==============================================================================

// D_INTERNAL_MD_T_NONE, _C, _P and _CP
//   constant: a row's traits: neither, callable, parsed, or both.
#define D_INTERNAL_MD_T_NONE  0u
#define D_INTERNAL_MD_T_C     D_PARSE_MDOC_TRAIT_CALLABLE
#define D_INTERNAL_MD_T_P     D_PARSE_MDOC_TRAIT_PARSED
#define D_INTERNAL_MD_T_CP    (D_PARSE_MDOC_TRAIT_CALLABLE |                 \
                               D_PARSE_MDOC_TRAIT_PARSED)
// D_INTERNAL_MD_F_NONE, _EOLN, _ARGS, _EOLN_ARGS and _LITERAL
//   constant: a row's flags, D_INTERNAL_MD_ROW_* as the rows name them.
#define D_INTERNAL_MD_F_NONE       0u
#define D_INTERNAL_MD_F_EOLN       D_INTERNAL_MD_ROW_EOLN
#define D_INTERNAL_MD_F_ARGS       D_INTERNAL_MD_ROW_ARGS
#define D_INTERNAL_MD_F_EOLN_ARGS  (D_INTERNAL_MD_ROW_EOLN |                  \
                                    D_INTERNAL_MD_ROW_ARGS)
#define D_INTERNAL_MD_F_LITERAL    D_INTERNAL_MD_ROW_LITERAL
// D_INTERNAL_MD_N_ANY, _SOME, _0, _1 and _2
//   constant: a row's count of words an in-line macro takes.
#define D_INTERNAL_MD_N_ANY   D_INTERNAL_MD_ARGS_ANY
#define D_INTERNAL_MD_N_SOME  D_INTERNAL_MD_ARGS_SOME
#define D_INTERNAL_MD_N_0     0
#define D_INTERNAL_MD_N_1     1
#define D_INTERNAL_MD_N_2     2

// D_INTERNAL_MD_R
//   macro: one row: the macro's name, its class, traits, count and flags,
// and its partner, each but the name as the short names above give it.
#define D_INTERNAL_MD_R(_name, _class, _traits, _count, _flags, _pair)        \
    { (_name),                                                                \
      (uint8_t)D_PARSE_MDOC_CLASS_##_class,                                   \
      (uint16_t)D_INTERNAL_MD_T_##_traits,                                    \
      (int8_t)D_INTERNAL_MD_N_##_count,                                       \
      (uint8_t)D_INTERNAL_MD_F_##_flags,                                      \
      (uint8_t)D_PARSE_MDOC_MACRO_##_pair }

// dj_internal_md_row
//   struct: one macro's row.
struct dj_internal_md_row
{
    const char* name;
    uint8_t     kind;     // enum dj_parse_mdoc_class
    uint16_t    traits;   // D_PARSE_MDOC_TRAIT_CALLABLE and _PARSED
    int8_t      count;    // words an in-line macro takes
    uint8_t     flags;    // D_INTERNAL_MD_ROW_*
    uint8_t     pair;     // the closing or the opening macro
};

// D_INTERNAL_MD_FIRST_MACRO
//   constant: the first macro that has a row, %A.
#define D_INTERNAL_MD_FIRST_MACRO  3

// dj_internal_md_rows
//   constant: each mdoc(7) macro's row, in the enumeration's order, from
// D_PARSE_MDOC_MACRO_PERCENT_A.
static const struct dj_internal_md_row dj_internal_md_rows[] =
{
    D_INTERNAL_MD_R("%A",  IN_LINE,          NONE, SOME, EOLN,      NONE),
    D_INTERNAL_MD_R("%B",  IN_LINE,          NONE, SOME, EOLN,      NONE),
    D_INTERNAL_MD_R("%C",  IN_LINE,          NONE, SOME, EOLN,      NONE),
    D_INTERNAL_MD_R("%D",  IN_LINE,          NONE, SOME, EOLN,      NONE),
    D_INTERNAL_MD_R("%I",  IN_LINE,          NONE, SOME, EOLN,      NONE),
    D_INTERNAL_MD_R("%J",  IN_LINE,          NONE, SOME, EOLN,      NONE),
    D_INTERNAL_MD_R("%N",  IN_LINE,          NONE, SOME, EOLN,      NONE),
    D_INTERNAL_MD_R("%O",  IN_LINE,          NONE, SOME, EOLN,      NONE),
    D_INTERNAL_MD_R("%P",  IN_LINE,          NONE, SOME, EOLN,      NONE),
    D_INTERNAL_MD_R("%Q",  IN_LINE,          NONE, SOME, EOLN,      NONE),
    D_INTERNAL_MD_R("%R",  IN_LINE,          NONE, SOME, EOLN,      NONE),
    D_INTERNAL_MD_R("%T",  IN_LINE,          NONE, SOME, EOLN,      NONE),
    D_INTERNAL_MD_R("%U",  IN_LINE,          NONE, SOME, EOLN,      NONE),
    D_INTERNAL_MD_R("%V",  IN_LINE,          NONE, SOME, EOLN,      NONE),
    D_INTERNAL_MD_R("Ac",  CLOSE,            CP,   ANY,  NONE,      AO),
    D_INTERNAL_MD_R("Ad",  IN_LINE,          CP,   SOME, NONE,      NONE),
    D_INTERNAL_MD_R("An",  IN_LINE,          CP,   SOME, ARGS,      NONE),
    D_INTERNAL_MD_R("Ao",  PARTIAL_EXPLICIT, CP,   ANY,  NONE,      AC),
    D_INTERNAL_MD_R("Ap",  IN_LINE,          CP,   0,    NONE,      NONE),
    D_INTERNAL_MD_R("Aq",  PARTIAL_IMPLICIT, CP,   ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Ar",  IN_LINE,          CP,   ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("At",  IN_LINE,          CP,   1,    NONE,      NONE),
    D_INTERNAL_MD_R("Bc",  CLOSE,            CP,   ANY,  NONE,      BO),
    D_INTERNAL_MD_R("Bd",  FULL_EXPLICIT,    NONE, ANY,  ARGS,      ED),
    D_INTERNAL_MD_R("Bf",  FULL_EXPLICIT,    NONE, ANY,  ARGS,      EF),
    D_INTERNAL_MD_R("Bk",  FULL_EXPLICIT,    NONE, ANY,  ARGS,      EK),
    D_INTERNAL_MD_R("Bl",  FULL_EXPLICIT,    NONE, ANY,  ARGS,      EL),
    D_INTERNAL_MD_R("Bo",  PARTIAL_EXPLICIT, CP,   ANY,  NONE,      BC),
    D_INTERNAL_MD_R("Bq",  PARTIAL_IMPLICIT, CP,   ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Brc", CLOSE,            CP,   ANY,  NONE,      BRO),
    D_INTERNAL_MD_R("Bro", PARTIAL_EXPLICIT, CP,   ANY,  NONE,      BRC),
    D_INTERNAL_MD_R("Brq", PARTIAL_IMPLICIT, CP,   ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Bsx", IN_LINE,          CP,   ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Bt",  IN_LINE,          NONE, 0,    EOLN,      NONE),
    D_INTERNAL_MD_R("Bx",  IN_LINE,          CP,   ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Cd",  IN_LINE,          CP,   SOME, NONE,      NONE),
    D_INTERNAL_MD_R("Cm",  IN_LINE,          CP,   SOME, NONE,      NONE),
    D_INTERNAL_MD_R("D1",  PARTIAL_IMPLICIT, P,    ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Db",  IN_LINE,          NONE, 1,    EOLN,      NONE),
    D_INTERNAL_MD_R("Dc",  CLOSE,            CP,   ANY,  NONE,      DO),
    D_INTERNAL_MD_R("Dd",  IN_LINE,          NONE, ANY,  EOLN,      NONE),
    D_INTERNAL_MD_R("Dl",  PARTIAL_IMPLICIT, P,    ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Do",  PARTIAL_EXPLICIT, CP,   ANY,  NONE,      DC),
    D_INTERNAL_MD_R("Dq",  PARTIAL_IMPLICIT, CP,   ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Dt",  IN_LINE,          NONE, ANY,  EOLN,      NONE),
    D_INTERNAL_MD_R("Dv",  IN_LINE,          CP,   SOME, NONE,      NONE),
    D_INTERNAL_MD_R("Dx",  IN_LINE,          CP,   ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Ec",  CLOSE,            CP,   ANY,  NONE,      EO),
    D_INTERNAL_MD_R("Ed",  CLOSE,            NONE, ANY,  NONE,      BD),
    D_INTERNAL_MD_R("Ef",  CLOSE,            NONE, ANY,  NONE,      BF),
    D_INTERNAL_MD_R("Ek",  CLOSE,            NONE, ANY,  NONE,      BK),
    D_INTERNAL_MD_R("El",  CLOSE,            NONE, ANY,  NONE,      BL),
    D_INTERNAL_MD_R("Em",  IN_LINE,          CP,   SOME, NONE,      NONE),
    D_INTERNAL_MD_R("En",  PARTIAL_IMPLICIT, CP,   ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Eo",  PARTIAL_EXPLICIT, CP,   ANY,  NONE,      EC),
    D_INTERNAL_MD_R("Er",  IN_LINE,          CP,   SOME, NONE,      NONE),
    D_INTERNAL_MD_R("Es",  IN_LINE,          CP,   2,    LITERAL,   NONE),
    D_INTERNAL_MD_R("Ev",  IN_LINE,          CP,   SOME, NONE,      NONE),
    D_INTERNAL_MD_R("Ex",  IN_LINE,          NONE, ANY,  EOLN_ARGS, NONE),
    D_INTERNAL_MD_R("Fa",  IN_LINE,          CP,   SOME, NONE,      NONE),
    D_INTERNAL_MD_R("Fc",  CLOSE,            CP,   ANY,  NONE,      FO),
    D_INTERNAL_MD_R("Fd",  IN_LINE,          NONE, SOME, EOLN,      NONE),
    D_INTERNAL_MD_R("Fl",  IN_LINE,          CP,   ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Fn",  IN_LINE,          CP,   SOME, NONE,      NONE),
    D_INTERNAL_MD_R("Fo",  PARTIAL_EXPLICIT, NONE, ANY,  NONE,      FC),
    D_INTERNAL_MD_R("Fr",  IN_LINE,          CP,   SOME, NONE,      NONE),
    D_INTERNAL_MD_R("Ft",  IN_LINE,          CP,   SOME, NONE,      NONE),
    D_INTERNAL_MD_R("Fx",  IN_LINE,          CP,   ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Hf",  IN_LINE,          NONE, ANY,  EOLN,      NONE),
    D_INTERNAL_MD_R("Ic",  IN_LINE,          CP,   SOME, NONE,      NONE),
    D_INTERNAL_MD_R("In",  IN_LINE,          CP,   1,    NONE,      NONE),
    D_INTERNAL_MD_R("It",  FULL_IMPLICIT,    P,    ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Lb",  IN_LINE,          NONE, SOME, EOLN,      NONE),
    D_INTERNAL_MD_R("Li",  IN_LINE,          CP,   SOME, NONE,      NONE),
    D_INTERNAL_MD_R("Lk",  IN_LINE,          CP,   SOME, LITERAL,   NONE),
    D_INTERNAL_MD_R("Lp",  IN_LINE,          NONE, 0,    EOLN,      NONE),
    D_INTERNAL_MD_R("Ms",  IN_LINE,          CP,   SOME, NONE,      NONE),
    D_INTERNAL_MD_R("Mt",  IN_LINE,          CP,   SOME, NONE,      NONE),
    D_INTERNAL_MD_R("Nd",  FULL_IMPLICIT,    NONE, ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Nm",  IN_LINE,          CP,   ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("No",  IN_LINE,          CP,   SOME, NONE,      NONE),
    D_INTERNAL_MD_R("Ns",  IN_LINE,          CP,   0,    NONE,      NONE),
    D_INTERNAL_MD_R("Nx",  IN_LINE,          CP,   ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Oc",  CLOSE,            CP,   ANY,  NONE,      OO),
    D_INTERNAL_MD_R("Oo",  PARTIAL_EXPLICIT, CP,   ANY,  NONE,      OC),
    D_INTERNAL_MD_R("Op",  PARTIAL_IMPLICIT, CP,   ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Os",  IN_LINE,          NONE, ANY,  EOLN,      NONE),
    D_INTERNAL_MD_R("Ot",  IN_LINE,          CP,   SOME, NONE,      NONE),
    D_INTERNAL_MD_R("Ox",  IN_LINE,          CP,   ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Pa",  IN_LINE,          CP,   ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Pc",  CLOSE,            CP,   ANY,  NONE,      PO),
    D_INTERNAL_MD_R("Pf",  IN_LINE,          CP,   1,    LITERAL,   NONE),
    D_INTERNAL_MD_R("Po",  PARTIAL_EXPLICIT, CP,   ANY,  NONE,      PC),
    D_INTERNAL_MD_R("Pp",  IN_LINE,          NONE, 0,    EOLN,      NONE),
    D_INTERNAL_MD_R("Pq",  PARTIAL_IMPLICIT, CP,   ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Qc",  CLOSE,            CP,   ANY,  NONE,      QO),
    D_INTERNAL_MD_R("Ql",  PARTIAL_IMPLICIT, CP,   ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Qo",  PARTIAL_EXPLICIT, CP,   ANY,  NONE,      QC),
    D_INTERNAL_MD_R("Qq",  PARTIAL_IMPLICIT, CP,   ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Re",  CLOSE,            NONE, ANY,  NONE,      RS),
    D_INTERNAL_MD_R("Rs",  PARTIAL_EXPLICIT, NONE, ANY,  NONE,      RE),
    D_INTERNAL_MD_R("Rv",  IN_LINE,          NONE, ANY,  EOLN_ARGS, NONE),
    D_INTERNAL_MD_R("Sc",  CLOSE,            CP,   ANY,  NONE,      SO),
    D_INTERNAL_MD_R("Sh",  FULL_IMPLICIT,    P,    ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Sm",  IN_LINE,          NONE, 1,    EOLN,      NONE),
    D_INTERNAL_MD_R("So",  PARTIAL_EXPLICIT, CP,   ANY,  NONE,      SC),
    D_INTERNAL_MD_R("Sq",  PARTIAL_IMPLICIT, CP,   ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Ss",  FULL_IMPLICIT,    P,    ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("St",  IN_LINE,          P,    1,    NONE,      NONE),
    D_INTERNAL_MD_R("Sx",  IN_LINE,          CP,   SOME, NONE,      NONE),
    D_INTERNAL_MD_R("Sy",  IN_LINE,          CP,   SOME, NONE,      NONE),
    D_INTERNAL_MD_R("Ta",  SPECIAL,          CP,   ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Tg",  IN_LINE,          NONE, 1,    EOLN,      NONE),
    D_INTERNAL_MD_R("Tn",  IN_LINE,          CP,   SOME, NONE,      NONE),
    D_INTERNAL_MD_R("Ud",  IN_LINE,          NONE, 0,    EOLN,      NONE),
    D_INTERNAL_MD_R("Ux",  IN_LINE,          CP,   ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Va",  IN_LINE,          CP,   ANY,  NONE,      NONE),
    D_INTERNAL_MD_R("Vt",  IN_LINE,          CP,   SOME, NONE,      NONE),
    D_INTERNAL_MD_R("Xc",  CLOSE,            CP,   ANY,  NONE,      XO),
    D_INTERNAL_MD_R("Xo",  PARTIAL_EXPLICIT, CP,   ANY,  NONE,      XC),
    D_INTERNAL_MD_R("Xr",  IN_LINE,          CP,   2,    NONE,      NONE)
};

D_STATIC_ASSERT( ( (sizeof(dj_internal_md_rows) /
                    sizeof(dj_internal_md_rows[0])) ==
                   ((size_t)D_PARSE_MDOC_MACRO_COUNT -
                    (size_t)D_INTERNAL_MD_FIRST_MACRO) ),
                 "the macro table has a row for each macro" );

// dj_internal_md_argument_names
//   constant: each argument's name, after its hyphen, by its enumeration.
static const char* const dj_internal_md_argument_names[] =
{
    "none",     "bullet",   "centered", "column",   "compact",  "dash",
    "diag",     "emphasis", "enum",     "filled",   "hang",     "hyphen",
    "inset",    "item",     "literal",  "nosplit",  "offset",   "ohang",
    "ragged",   "split",    "std",      "symbolic", "tag",      "unfilled",
    "width",    "words"
};

// D_INTERNAL_MD_ARG_BIT
//   macro: an argument's bit in a macro's set of arguments.
#define D_INTERNAL_MD_ARG_BIT(_argument)  (1u << (unsigned)(_argument))

// dj_internal_md_requests
//   constant: roff(7)'s requests, by name, in byte order.
static const char* const dj_internal_md_requests[] =
{
    "BP", "CL", "EN", "EP", "EQ", "IX", "PI", "T&", "TE", "TS", "ab", "ad",
    "af", "aln", "als", "am", "am1", "ami", "ami1", "as", "as1", "asciify",
    "backtrace", "bd", "bleedat", "blm", "box", "boxa", "bp", "br", "break",
    "breakchar", "brnl", "brp", "brpnl", "c2", "cc", "ce", "cf", "cflags",
    "ch", "char", "chop", "class", "close", "color", "composite", "continue",
    "cp", "cropat", "cs", "cu", "da", "dch", "de", "de1", "defcolor", "dei",
    "dei1", "device", "devicem", "di", "do", "ds", "ds1", "dt", "dwh", "ec",
    "ecr", "ecs", "el", "em", "eo", "errprint", "ev", "evc", "ex", "fallback",
    "fam", "fc", "fchar", "fcolor", "fdeferlig", "feature", "fi", "fkern",
    "fl", "flig", "fp", "fps", "fschar", "fspacewidth", "fspecial", "ft",
    "ftr", "fzoom", "gcolor", "hc", "hcode", "hidechar", "hla", "hlm", "hpf",
    "hpfa", "hpfcode", "hw", "hy", "hydefault", "hylang", "hylen", "hym",
    "hypp", "hys", "ie", "if", "ig", "in", "index", "it", "itc", "kern",
    "kernafter", "kernbefore", "kernpair", "lc", "lc_ctype", "lds", "length",
    "letadj", "lf", "lg", "lhang", "linetabs", "ll", "lnr", "lnrf", "lpfx",
    "ls", "lsm", "lt", "mc", "mediasize", "minss", "mk", "mso", "msoquiet",
    "na", "ne", "nf", "nh", "nhychar", "nm", "nn", "nop", "nr", "nroff", "ns",
    "nx", "open", "opena", "os", "output", "padj", "papersize", "pc", "pchar",
    "pcolor", "pcomposite", "pev", "phw", "pi", "pl", "pline", "pm", "pn",
    "pnr", "po", "ps", "psbb", "pshape", "pso", "pstream", "ptr", "pvs", "pwh",
    "rchar", "rd", "recursionlimit", "return", "rfschar", "rhang", "rj", "rm",
    "rn", "rnn", "rr", "rs", "rt", "schar", "sentchar", "shc", "shift",
    "sizes", "so", "soquiet", "sp", "spacewidth", "special", "spreadwarn",
    "ss", "stringdown", "stringup", "sty", "substring", "sv", "sy", "ta", "tc",
    "ti", "tkf", "tl", "tm", "tm1", "tmc", "tr", "track", "transchar", "trf",
    "trimat", "trin", "trnt", "troff", "uf", "ul", "unformat", "unwatch",
    "unwatchn", "vpt", "vs", "warn", "warnscale", "watch", "watchlength",
    "watchn", "wh", "while", "write", "writec", "writem", "xflag"
};

/**
 * @brief A macro's row.
 *
 * @param[in] _macro  the macro.
 * @return the row, or NULL for a macro with none.
 */
static
const struct dj_internal_md_row*
d_internal_md_row(
    int _macro
)
{
    // only mdoc's own macros have rows
    if ( (_macro < D_INTERNAL_MD_FIRST_MACRO) ||
         (_macro >= (int)D_PARSE_MDOC_MACRO_COUNT) )
    {
        return NULL;
    }

    return &dj_internal_md_rows[_macro - D_INTERNAL_MD_FIRST_MACRO];
}

/*
d_internal_md_row_flags
  The row's flags; a request's and an unknown name's are none.
*/
uint8_t
d_internal_md_row_flags(
    int _macro
)
{
    const struct dj_internal_md_row* row = d_internal_md_row(_macro);

    return (row != NULL) ? row->flags : (uint8_t)0u;
}

/*
d_internal_md_row_args
  The row's count; a request takes any number.
*/
int
d_internal_md_row_args(
    int _macro
)
{
    const struct dj_internal_md_row* row = d_internal_md_row(_macro);

    return (row != NULL) ? (int)row->count : D_INTERNAL_MD_ARGS_ANY;
}

/*
d_internal_md_row_pair
  The row's partner.
*/
int
d_internal_md_row_pair(
    int _macro
)
{
    const struct dj_internal_md_row* row = d_internal_md_row(_macro);

    return (row != NULL) ? (int)row->pair : (int)D_PARSE_MDOC_MACRO_NONE;
}

/**
 * @brief The arguments a macro takes, as a set of D_INTERNAL_MD_ARG_BIT.
 *
 * @param[in] _macro  the macro.
 * @return the set; 0 for a macro that takes none.
 */
static
uint32_t
d_internal_md_argument_set(
    int _macro
)
{
    // the seven macros that take flags, as mdoc(7)'s reference gives them
    switch (_macro)
    {
        case D_PARSE_MDOC_MACRO_AN:
            return ( D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_SPLIT) |
                     D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_NOSPLIT) );
        case D_PARSE_MDOC_MACRO_BD:
            return ( D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_CENTERED) |
                     D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_FILLED)   |
                     D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_LITERAL)  |
                     D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_RAGGED)   |
                     D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_UNFILLED) |
                     D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_OFFSET)   |
                     D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_COMPACT) );
        case D_PARSE_MDOC_MACRO_BF:
            return ( D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_EMPHASIS) |
                     D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_LITERAL)  |
                     D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_SYMBOLIC) );
        case D_PARSE_MDOC_MACRO_BK:
            return D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_WORDS);
        case D_PARSE_MDOC_MACRO_BL:
            return ( D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_BULLET)  |
                     D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_COLUMN)  |
                     D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_DASH)    |
                     D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_DIAG)    |
                     D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_ENUM)    |
                     D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_HANG)    |
                     D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_HYPHEN)  |
                     D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_INSET)   |
                     D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_ITEM)    |
                     D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_OHANG)   |
                     D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_TAG)     |
                     D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_WIDTH)   |
                     D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_OFFSET)  |
                     D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_COMPACT) );
        case D_PARSE_MDOC_MACRO_EX:
        case D_PARSE_MDOC_MACRO_RV:
            return D_INTERNAL_MD_ARG_BIT(D_PARSE_MDOC_ARG_STD);
        default:
            return 0u;
    }
}

/*
d_internal_md_argument_find
  The argument of that name, where it is one the macro takes.
*/
int
d_internal_md_argument_find(
    int         _macro,
    const char* _name,
    uint32_t    _size
)
{
    const uint32_t set = d_internal_md_argument_set(_macro);

    // each argument the macro takes, by name
    for (int i = 1; i <= (int)D_PARSE_MDOC_ARG_WORDS; ++i)
    {
        const char* name = dj_internal_md_argument_names[i];

        // one the macro takes, spelled the same
        if ( ((set & D_INTERNAL_MD_ARG_BIT(i)) != 0u)  &&
             (strlen(name) == (size_t)_size)           &&
             (memcmp(name,
                     _name,
                     (size_t)_size) == 0) )
        {
            return i;
        }
    }

    return (int)D_PARSE_MDOC_ARG_NONE;
}

/**
 * @brief Orders a name against a NUL-terminated one, byte by byte.
 *
 * @param[in] _name   the name.
 * @param[in] _size   its bytes.
 * @param[in] _other  the other, NUL-terminated.
 * @return less than, equal to or greater than 0, as the name orders.
 */
static
int
d_internal_md_order(
    const char* _name,
    size_t      _size,
    const char* _other
)
{
    const size_t other = strlen(_other);
    const size_t least = (_size < other) ? _size : other;
    const int    bytes = memcmp(_name,
                                _other,
                                least);

    // the bytes they share decide, then the shorter comes first
    if (bytes != 0)
    {
        return bytes;
    }

    return (_size < other) ? -1 : ((_size > other) ? 1 : 0);
}

/*
d_internal_md_is_request
  A binary search of roff(7)'s requests.
*/
bool
d_internal_md_is_request(
    const char* _name,
    uint32_t    _size
)
{
    size_t low  = 0u;
    size_t high = sizeof(dj_internal_md_requests) /
                  sizeof(dj_internal_md_requests[0]);

    // halve the range until the name is found or the range is empty
    while (low < high)
    {
        const size_t middle = low + ((high - low) / 2u);
        const int    order  =
            d_internal_md_order(_name,
                                (size_t)_size,
                                dj_internal_md_requests[middle]);

        // the name is the middle one, or lies on one side of it
        if (order == 0)
        {
            return true;
        }

        // before the middle, or after it
        if (order < 0)
        {
            high = middle;
        }
        else
        {
            low = middle + 1u;
        }
    }

    return false;
}
//==============================================================================
// 3.  STORAGE AND REPORTS
//==============================================================================

/**
 * @brief Readies a chunk at the start of some bytes.
 *
 * @param[out] _bytes     the bytes, aligned for any member.
 * @param[in]  _capacity  their count, the header's among them.
 * @param[in]  _heap      1 where the bytes came from the heap.
 * @return the chunk.
 */
static
struct dj_internal_md_chunk*
d_internal_md_chunk_make(
    void*    _bytes,
    uint32_t _capacity,
    uint8_t  _heap
)
{
    struct dj_internal_md_chunk* chunk = (struct dj_internal_md_chunk*)_bytes;

    memset(chunk,
           0,
           sizeof(*chunk));
    chunk->capacity = _capacity;
    chunk->used     = (uint32_t)sizeof(*chunk);
    chunk->heap     = _heap;

    return chunk;
}

/**
 * @brief A new chunk from the heap, large enough for a request, or NULL where
 *        the build or the heap allows none.
 *
 * @param[in,out] _reader  the reader.
 * @param[in]     _need    the bytes the request needs, aligned.
 * @return the chunk, first in the reader's list; NULL for none.
 */
static
struct dj_internal_md_chunk*
d_internal_md_chunk_grow(
    struct dj_parse_mdoc_reader*       _reader,
    uint32_t                           _need
)
{
#if (D_INTERNAL_PARSE_MDOC_HEAP == 1)
    struct dj_internal_md_chunk* last   = (struct dj_internal_md_chunk*)
                                          _reader->chunks;
    uint32_t                     bytes  = (uint32_t)
                                          D_PARSE_MDOC_CHUNK_BYTES;
    uint32_t                     header = (uint32_t)
                                          sizeof(struct dj_internal_md_chunk);

    // the caller's storage is the only storage
    if (_reader->buffer != NULL)
    {
        return NULL;
    }

    // each chunk twice the last, and at least the request
    if ( (last != NULL) &&
         (last->capacity <= 0x40000000u) )
    {
        bytes = last->capacity * 2u;
    }

    // a request too large for any chunk's size
    if (_need > 0xFFFFFFFFu - header)
    {
        return NULL;
    }

    // the request where it is larger
    if (bytes < _need + header)
    {
        bytes = _need + header;
    }

    void* bytes_at = malloc((size_t)bytes);

    // the heap has none to give
    if (bytes_at == NULL)
    {
        return NULL;
    }

    struct dj_internal_md_chunk* chunk = d_internal_md_chunk_make(bytes_at,
                                                                  bytes,
                                                                  1u);
    chunk->next = last;
    _reader->chunks = chunk;

    return chunk;
#else
    // the build lets the reader take nothing from the heap
    (void)_reader;
    (void)_need;

    return NULL;
#endif  // D_INTERNAL_PARSE_MDOC_HEAP
}

/*
d_internal_md_take
  Takes storage from the newest chunk, or from a new one.
*/
void*
d_internal_md_take(
    struct dj_parse_mdoc_reader*       _reader,
    uint32_t                           _size,
    const char*                        _what
)
{
    struct dj_internal_md_chunk* chunk = (struct dj_internal_md_chunk*)
                                         _reader->chunks;
    uint32_t                     need  = (_size + 7u) & ~7u;
    struct dj_parse_diag_fact    fact  = {0};

    // the newest chunk, if it has room; else a new one
    if ( (chunk == NULL)  ||
         (need < _size)   ||
         (chunk->capacity - chunk->used < need) )
    {
        chunk = d_internal_md_chunk_grow(_reader,
                                         need);
    }

    // no storage is left: the reader stops, and says why
    if ( (chunk == NULL) ||
         (need < _size) )
    {
        // a reader that failed has reported already
        if (_reader->state != (uint8_t)D_INTERNAL_MD_FAILED)
        {
            fact = d_parse_diag_fact_text("what",
                                          _what,
                                          (uint32_t)strlen(_what));
            d_internal_md_report(_reader,
                                 (int)D_PARSE_SEVERITY_FATAL,
                                 (uint16_t)D_PARSE_MDOC_DIAG_STORAGE,
                                 d_parse_span_unknown(),
                                 &fact,
                                 1u);
            _reader->state = (uint8_t)D_INTERNAL_MD_FAILED;
        }

        return NULL;
    }

    uint8_t* at = ((uint8_t*)chunk) + chunk->used;
    chunk->used += need;
    memset(at,
           0,
           (size_t)need);

    return at;
}

/*
d_internal_md_copy
  Copies bytes into storage, with a NUL after them.
*/
char*
d_internal_md_copy(
    struct dj_parse_mdoc_reader*       _reader,
    const char*                        _data,
    uint32_t                           _size
)
{
    // the NUL needs a byte of its own
    if (_size == 0xFFFFFFFFu)
    {
        return NULL;
    }

    char* out = (char*)d_internal_md_take(_reader,
                                          _size + 1u,
                                          "text");

    // an empty copy needs no bytes
    if ( (out != NULL) &&
         (_size != 0u) )
    {
        memcpy(out,
               _data,
               (size_t)_size);
    }

    return out;
}

/*
d_internal_md_send
  The first report counted, as the reader's; each given its domain and its
template; all reported together where there is a sink.
*/
void
d_internal_md_send(
    struct dj_parse_mdoc_reader* _reader,
    struct dj_parse_diag_report* _reports,
    uint32_t                     _count
)
{
    // count what the reader reports, whatever the sink keeps
    if (_reports[0].severity >= (uint8_t)D_PARSE_SEVERITY_ERROR)
    {
        _reader->errors += 1u;
    }
    else if (_reports[0].severity == (uint8_t)D_PARSE_SEVERITY_WARNING)
    {
        _reader->warnings += 1u;
    }

    // nothing more to do without a sink
    if (_reader->sink == NULL)
    {
        return;
    }

    // each report's domain and template
    for (uint32_t i = 0u; i < _count; ++i)
    {
        _reports[i].domain  = (uint16_t)D_PARSE_DIAG_DOMAIN_MDOC;
        _reports[i].pattern = d_internal_md_pattern(_reports[i].code);
    }

    (void)d_parse_diag_report(_reader->sink,
                              _reports,
                              _count);

    return;
}

/*
d_internal_md_report
  One report, with no note and no flag.
*/
void
d_internal_md_report(
    struct dj_parse_mdoc_reader*       _reader,
    int                                _severity,
    uint16_t                           _code,
    struct dj_parse_span               _span,
    const struct dj_parse_diag_fact*   _facts,
    uint16_t                           _fact_count
)
{
    struct dj_parse_diag_report report = {0};

    memset(&report,
           0,
           sizeof(report));
    report.severity   = (uint8_t)_severity;
    report.code       = _code;
    report.span       = _span;
    report.facts      = _facts;
    report.fact_count = (_facts != NULL) ? _fact_count : (uint16_t)0u;

    d_internal_md_send(_reader,
                       &report,
                       1u);

    return;
}

/*
d_internal_md_span
  A run's span, its column counted in code points from its line's start.
*/
struct dj_parse_span
d_internal_md_span(
    struct dj_parse_mdoc_reader*       _reader,
    uint32_t                           _offset,
    uint32_t                           _length,
    uint32_t                           _start,
    uint32_t                           _line
)
{
    const unsigned char* text   = (const unsigned char*)_reader->source->text;
    uint32_t             column = 1u;
    uint32_t             i      = _start;

    // from the last column counted, where it stands before this one on
    // the same line, so a long line is counted once
    if ( (_reader->column_value != 0u)     &&
         (_reader->column_line == _start)  &&
         (_reader->column_offset <= _offset) )
    {
        i      = _reader->column_offset;
        column = _reader->column_value;
    }

    // each byte that begins a character is a column
    for (; i < _offset; ++i)
    {
        // a lead or single byte begins a character
        if ((text[i] & 0xC0u) != 0x80u)
        {
            column += 1u;
        }
    }

    _reader->column_line   = _start;
    _reader->column_offset = _offset;
    _reader->column_value  = column;

    // a byte-order mark at the text's start counts no column
    if ( (_start == 0u)                   &&
         (_offset >= 3u)                  &&
         (_reader->source->length >= 3u)  &&
         (text[0] == 0xEFu)               &&
         (text[1] == 0xBBu)               &&
         (text[2] == 0xBFu) )
    {
        column -= 1u;
    }

    return d_parse_span_located(_reader->source->id,
                                _offset,
                                _length,
                                _line,
                                column);
}


//==============================================================================
// 4.  CHARACTERS
//==============================================================================

/*
d_internal_md_utf8
  One character's code point and bytes, as Table 3-7 of the Unicode
Standard reads UTF-8; 0 where the bytes are not well formed.
*/
uint32_t
d_internal_md_utf8(
    const char* _text,
    uint32_t    _size,
    uint32_t*   _code
)
{
    const unsigned char* s      = (const unsigned char*)_text;
    uint32_t             length = 0u;
    uint32_t             code   = 0u;
    uint32_t             low    = 0x80u;
    uint32_t             high   = 0xBFu;

    // the first byte says how many follow
    if (_size == 0u)
    {
        return 0u;
    }

    // ASCII: one byte
    if (s[0] < 0x80u)
    {
        *_code = s[0];

        return 1u;
    }

    // a two-byte form, its lead byte past the overlong ones
    if ( (s[0] >= 0xC2u) &&
         (s[0] <= 0xDFu) )
    {
        length = 2u;
        code   = s[0] & 0x1Fu;
    }
    else if ( (s[0] >= 0xE0u) &&
              (s[0] <= 0xEFu) )
    {
        length = 3u;
        code   = s[0] & 0x0Fu;
        low    = (s[0] == 0xE0u) ? 0xA0u : 0x80u;
        high   = (s[0] == 0xEDu) ? 0x9Fu : 0xBFu;
    }
    else if ( (s[0] >= 0xF0u) &&
              (s[0] <= 0xF4u) )
    {
        length = 4u;
        code   = s[0] & 0x07u;
        low    = (s[0] == 0xF0u) ? 0x90u : 0x80u;
        high   = (s[0] == 0xF4u) ? 0x8Fu : 0xBFu;
    }
    else
    {
        return 0u;
    }

    // a form cut short by the text's end
    if (_size < length)
    {
        return 0u;
    }

    // the second byte has the narrowed range; the rest the plain one
    for (uint32_t i = 1u; i < length; ++i)
    {
        // each continuation byte in the range its place allows
        if ( (s[i] < low) ||
             (s[i] > high) )
        {
            return 0u;
        }

        code = (code << 6) | (s[i] & 0x3Fu);
        low  = 0x80u;
        high = 0xBFu;
    }

    *_code = code;

    return length;
}

/*
d_internal_md_put_utf8
  A code point's UTF-8, or its length where there is no room to write it;
U+FFFD for one that is no scalar value.
*/
uint32_t
d_internal_md_put_utf8(
    uint32_t _code,
    char*    _out
)
{
    unsigned char bytes[4] = {0u, 0u, 0u, 0u};
    uint32_t      length   = 4u;

    // a surrogate, or past the last plane, is no character
    if ( (_code > 0x10FFFFu) ||
         ( (_code >= 0xD800u) &&
           (_code <= 0xDFFFu) ) )
    {
        _code = 0xFFFDu;
    }

    // one byte, two, three, or four
    if (_code < 0x80u)
    {
        length   = 1u;
        bytes[0] = (unsigned char)_code;
    }
    else if (_code < 0x800u)
    {
        length   = 2u;
        bytes[0] = (unsigned char)(0xC0u | (_code >> 6));
        bytes[1] = (unsigned char)(0x80u | (_code & 0x3Fu));
    }
    else if (_code < 0x10000u)
    {
        length   = 3u;
        bytes[0] = (unsigned char)(0xE0u | (_code >> 12));
        bytes[1] = (unsigned char)(0x80u | ((_code >> 6) & 0x3Fu));
        bytes[2] = (unsigned char)(0x80u | (_code & 0x3Fu));
    }
    else
    {
        bytes[0] = (unsigned char)(0xF0u | (_code >> 18));
        bytes[1] = (unsigned char)(0x80u | ((_code >> 12) & 0x3Fu));
        bytes[2] = (unsigned char)(0x80u | ((_code >> 6) & 0x3Fu));
        bytes[3] = (unsigned char)(0x80u | (_code & 0x3Fu));
    }

    // only counted, where there is no room
    if (_out != NULL)
    {
        memcpy(_out,
               bytes,
               (size_t)length);
    }

    return length;
}


//==============================================================================
// 5.  THE EVENTS
//==============================================================================

/**
 * @brief Reads the page into nodes, on the first call.
 *
 * @param[in,out] _reader  the reader, nothing read yet.
 * @return true, or false where a limit stopped it, reported.
 */
static
bool
d_internal_md_read(
    struct dj_parse_mdoc_reader* _reader
)
{
    struct dj_internal_md_parser p = {0};

    // a page a span cannot reach is refused whole
    if (_reader->source->length > (size_t)0xFFFFFFFFu)
    {
        d_internal_md_report(_reader,
                             (int)D_PARSE_SEVERITY_FATAL,
                             (uint16_t)D_PARSE_MDOC_DIAG_TOO_LARGE,
                             d_parse_span_unknown(),
                             NULL,
                             0u);
        _reader->state = (uint8_t)D_INTERNAL_MD_FAILED;

        return false;
    }

    memset(&p,
           0,
           sizeof(p));
    p.reader = _reader;
    p.text   = _reader->source->text;
    p.length = (uint32_t)_reader->source->length;

    struct dj_internal_md_node* document = (struct dj_internal_md_node*)
        d_internal_md_take(_reader,
                           (uint32_t)sizeof(struct dj_internal_md_node),
                           "nodes");

    // no room even for the document
    if (document == NULL)
    {
        return false;
    }

    document->type    = (uint8_t)D_PARSE_MDOC_NODE_DOCUMENT;
    document->open    = 1u;
    document->end     = p.length;
    document->line    = 1u;
    p.document        = document;
    p.current         = document;
    p.depth           = 1u;
    _reader->document = document;

    // the lines, then every block left open, read into the nodes
    if ( (!d_internal_md_prepare(&p)) ||
         (!d_internal_md_parse(&p)) )
    {
        _reader->state = (uint8_t)D_INTERNAL_MD_FAILED;

        return false;
    }

    return true;
}

/**
 * @brief Fills an event from a node.
 *
 * @param[in,out] _reader  the reader, whose depth the event takes.
 * @param[in]     _node    the node.
 * @param[in]     _kind    enum dj_parse_mdoc_event_kind.
 * @param[out]    _event   the event.
 */
static
void
d_internal_md_give(
    struct dj_parse_mdoc_reader*      _reader,
    const struct dj_internal_md_node* _node,
    int                               _kind,
    struct dj_parse_mdoc_event*       _event
)
{
    _event->kind     = (uint8_t)_kind;
    _event->node     = _node->type;
    _event->argument = _node->argument;
    _event->macro    = _node->macro;
    _event->flags    = _node->flags;
    _event->depth    = _reader->depth;
    _event->span     = d_internal_md_span(_reader,
                                          _node->offset,
                                          _node->end - _node->offset,
                                          _node->line_start,
                                          _node->line);
    _event->text     = _node->text;
    _event->size     = _node->size;

    return;
}

/**
 * @brief Moves the walk past a node it has left or given whole: to its next
 *        sibling, or out to its parent.
 *
 * @param[in,out] _reader  the reader.
 * @param[in]     _node    the node.
 */
static
void
d_internal_md_advance(
    struct dj_parse_mdoc_reader*      _reader,
    const struct dj_internal_md_node* _node
)
{
    // the document left is the end
    if (_node->parent == NULL)
    {
        _reader->state = (uint8_t)D_INTERNAL_MD_DONE;
        _reader->at    = NULL;

        return;
    }

    // the next sibling is entered; with none, the parent is left
    if (_node->next != NULL)
    {
        _reader->at      = _node->next;
        _reader->leaving = 0u;
    }
    else
    {
        _reader->at      = _node->parent;
        _reader->leaving = 1u;
    }

    return;
}


//==============================================================================
// 6.  THE READER
//==============================================================================

/*
d_parse_mdoc_reader_init
  A reader over a source, nothing read yet.
*/
void
d_parse_mdoc_reader_init(
    struct dj_parse_mdoc_reader* _reader,
    const struct dj_source*      _source,
    struct dj_parse_diag_sink*   _sink,
    unsigned                     _options
)
{
    memset(_reader,
           0,
           sizeof(*_reader));
    _reader->source    = _source;
    _reader->sink      = _sink;
    _reader->options   = _options;
    _reader->depth_max = (uint32_t)D_CFG_PARSE_MDOC_DEPTH_MAX;
    _reader->state     = (uint8_t)D_INTERNAL_MD_FRESH;

    return;
}

/*
d_parse_mdoc_reader_storage
  The caller's storage, which the reader then uses alone.
*/
void
d_parse_mdoc_reader_storage(
    struct dj_parse_mdoc_reader* _reader,
    void*                        _buffer,
    uint32_t                     _capacity
)
{
    // only before the first event, and only storage that holds a chunk
    if ( (_reader->state != (uint8_t)D_INTERNAL_MD_FRESH) ||
         (_reader->chunks != NULL) )
    {
        return;
    }

    _reader->buffer          = NULL;
    _reader->buffer_capacity = 0u;

    // no buffer: the reader keeps to the heap, where it may
    if (_buffer == NULL)
    {
        return;
    }

    // the chunk begins where any member may be aligned
    const uintptr_t at   = (uintptr_t)_buffer;
    const uint32_t  skip = (uint32_t)((8u - (at & 7u)) & 7u);

    // a buffer too small for one chunk's header and a byte
    if ( (_capacity < skip) ||
         (_capacity - skip <= (uint32_t)sizeof(struct dj_internal_md_chunk)) )
    {
        return;
    }

    _reader->buffer          = _buffer;
    _reader->buffer_capacity = _capacity;
    _reader->chunks          =
        d_internal_md_chunk_make((uint8_t*)_buffer + skip,
                                 (_capacity - skip) & ~7u,
                                 0u);

    return;
}

/*
d_parse_mdoc_reader_depth
  A lower limit on nesting for one reader.
*/
void
d_parse_mdoc_reader_depth(
    struct dj_parse_mdoc_reader* _reader,
    uint32_t                     _limit
)
{
    // only before the first event; 0 or past the knob is the knob
    if (_reader->state != (uint8_t)D_INTERNAL_MD_FRESH)
    {
        return;
    }

    _reader->depth_max = ( (_limit == 0u) ||
                           (_limit > (uint32_t)D_CFG_PARSE_MDOC_DEPTH_MAX) )
                         ? (uint32_t)D_CFG_PARSE_MDOC_DEPTH_MAX
                         : _limit;

    // the limit is at least the document and one node
    if (_reader->depth_max < 2u)
    {
        _reader->depth_max = 2u;
    }

    return;
}

/*
d_parse_mdoc_next
  The next event: the page read on the first call, then one node's event
each call.
*/
int
d_parse_mdoc_next(
    struct dj_parse_mdoc_reader* _reader,
    struct dj_parse_mdoc_event*  _event
)
{
    struct dj_parse_mdoc_event  spare = {0};
    struct dj_parse_mdoc_event* event = (_event != NULL) ? _event : &spare;

    memset(event,
           0,
           sizeof(*event));

    // the first call reads the page
    if ( (_reader->state == (uint8_t)D_INTERNAL_MD_FRESH) &&
         (d_internal_md_read(_reader)) )
    {
        _reader->state   = (uint8_t)D_INTERNAL_MD_WALKING;
        _reader->at      = _reader->document;
        _reader->leaving = 0u;
        _reader->depth   = 0u;
    }

    // a failed reader gives its error again
    if (_reader->state == (uint8_t)D_INTERNAL_MD_FAILED)
    {
        event->kind = (uint8_t)D_PARSE_MDOC_EVENT_ERROR;

        return (int)D_PARSE_MDOC_EVENT_ERROR;
    }

    // past the document's end, the end
    if ( (_reader->state != (uint8_t)D_INTERNAL_MD_WALKING) ||
         (_reader->at == NULL) )
    {
        _reader->state = (uint8_t)D_INTERNAL_MD_DONE;
        event->kind    = (uint8_t)D_PARSE_MDOC_EVENT_END;

        return (int)D_PARSE_MDOC_EVENT_END;
    }

    const struct dj_internal_md_node* node = (const struct dj_internal_md_node*)
                                             _reader->at;

    // a node left: its exit, then past it
    if (_reader->leaving != 0u)
    {
        _reader->depth -= 1u;
        d_internal_md_give(_reader,
                           node,
                           (int)D_PARSE_MDOC_EVENT_EXIT,
                           event);
        d_internal_md_advance(_reader,
                              node);

        return (int)D_PARSE_MDOC_EVENT_EXIT;
    }

    // text and comments are given whole
    if ( (node->type == (uint8_t)D_PARSE_MDOC_NODE_TEXT) ||
         (node->type == (uint8_t)D_PARSE_MDOC_NODE_COMMENT) )
    {
        d_internal_md_give(_reader,
                           node,
                           (int)D_PARSE_MDOC_EVENT_LEAF,
                           event);
        d_internal_md_advance(_reader,
                              node);

        return (int)D_PARSE_MDOC_EVENT_LEAF;
    }

    // any other node is entered, then its children, then left
    d_internal_md_give(_reader,
                       node,
                       (int)D_PARSE_MDOC_EVENT_ENTER,
                       event);
    _reader->depth += 1u;

    // its first child next, or, with none, its exit
    if (node->first != NULL)
    {
        _reader->at = node->first;
    }
    else
    {
        _reader->leaving = 1u;
    }

    return (int)D_PARSE_MDOC_EVENT_ENTER;
}

/*
d_parse_mdoc_reader_release
  The heap's chunks given back; the reader can read no more.
*/
void
d_parse_mdoc_reader_release(
    struct dj_parse_mdoc_reader* _reader
)
{
    // nothing to release
    if (_reader == NULL)
    {
        return;
    }

#if (D_INTERNAL_PARSE_MDOC_HEAP == 1)
    // each chunk from the heap goes back to it
    struct dj_internal_md_chunk* chunk = (struct dj_internal_md_chunk*)
                                         _reader->chunks;

    // each chunk, until the last
    while (chunk != NULL)
    {
        struct dj_internal_md_chunk* const next = chunk->next;

        // a chunk the caller gave stays the caller's
        if (chunk->heap != 0u)
        {
            free(chunk);
        }

        chunk = next;
    }
#endif

    _reader->chunks   = NULL;
    _reader->document = NULL;
    _reader->strings  = NULL;
    _reader->at       = NULL;
    _reader->state    = (uint8_t)D_INTERNAL_MD_DONE;

    return;
}


//==============================================================================
// 7.  MACROS AND NAMES
//==============================================================================

/*
d_parse_mdoc_macro_find
  A binary search of the rows, which stand in the byte order of their names.
*/
int
d_parse_mdoc_macro_find(
    const char* _name,
    size_t      _size
)
{
    size_t low  = 0u;
    size_t high = sizeof(dj_internal_md_rows) / sizeof(dj_internal_md_rows[0]);

    // a name no macro has
    if ( (_name == NULL)  ||
         (_size == 0u)    ||
         (_size > 3u) )
    {
        return (int)D_PARSE_MDOC_MACRO_NONE;
    }

    // halve the range until the name is found or the range is empty
    while (low < high)
    {
        const size_t middle = low + ((high - low) / 2u);
        const int    order  =
            d_internal_md_order(_name,
                                _size,
                                dj_internal_md_rows[middle].name);

        // the name is the middle one's, or lies on one side of it
        if (order == 0)
        {
            return (int)middle + D_INTERNAL_MD_FIRST_MACRO;
        }

        // before the middle, or after it
        if (order < 0)
        {
            high = middle;
        }
        else
        {
            low = middle + 1u;
        }
    }

    return (int)D_PARSE_MDOC_MACRO_NONE;
}

/*
d_parse_mdoc_macro_traits
  The row's class and traits; a request is in-line, an unknown name nothing.
*/
uint32_t
d_parse_mdoc_macro_traits(
    int _macro
)
{
    const struct dj_internal_md_row* row = d_internal_md_row(_macro);

    // a request reads as an in-line macro that calls nothing
    if (_macro == (int)D_PARSE_MDOC_MACRO_ROFF)
    {
        return (uint32_t)D_PARSE_MDOC_CLASS_IN_LINE;
    }

    // NONE and UNKNOWN have no row
    if (row == NULL)
    {
        return 0u;
    }

    return (uint32_t)row->kind | (uint32_t)row->traits;
}

/*
d_parse_mdoc_macro_name
  A macro's name, as a macro line writes it.
*/
const char*
d_parse_mdoc_macro_name(
    int _macro
)
{
    const struct dj_internal_md_row* row = d_internal_md_row(_macro);

    // the three that have no row
    if (_macro == (int)D_PARSE_MDOC_MACRO_ROFF)
    {
        return "roff";
    }

    // an unknown macro
    if (_macro == (int)D_PARSE_MDOC_MACRO_UNKNOWN)
    {
        return "unknown";
    }

    return (row != NULL) ? row->name : "none";
}

/*
d_parse_mdoc_node_name
  A node's name.
*/
const char*
d_parse_mdoc_node_name(
    int _node
)
{
    // dj_internal_md_node_names
    //   constant: each node's name, by its value.
    static const char* const dj_internal_md_node_names[] =
    {
        "none", "document", "block", "head", "body", "tail", "cell",
        "element", "argument", "text", "comment", "end"
    };

    // a number no node has
    if ( (_node < 0) ||
         (_node > (int)D_PARSE_MDOC_NODE_END) )
    {
        return "none";
    }

    return dj_internal_md_node_names[_node];
}

/*
d_parse_mdoc_argument_name
  An argument's name, after its hyphen.
*/
const char*
d_parse_mdoc_argument_name(
    int _argument
)
{
    // a number no argument has
    if ( (_argument <= 0) ||
         (_argument > (int)D_PARSE_MDOC_ARG_WORDS) )
    {
        return "none";
    }

    return dj_internal_md_argument_names[_argument];
}
