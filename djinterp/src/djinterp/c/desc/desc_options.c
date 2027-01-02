/*******************************************************************************
* djinterp [desc]                                                 desc_options.c
*
*   desc's djin, "desc", and what the units engine asks of it: the ring and
* the layers in force; what a session asks of it, how ties are parted and
* whether it asks which is meant (DS92 A); and the tree desc's djin reads
* lexicons from (DS51 B). Without the djin, the knobs answer.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/desc/desc_options.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.12
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../inc/djinterp/c/desc/desc_options.h"  // corresponding header
// std
#include <stddef.h>  // NULL
#include <string.h>  // strcmp, strlen
// djinterp
#include "../../../../inc/djinterp/c/desc/desc_machines.h"  // D_DESC_TEXT_*
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t, uint32_t,
                                                       // INT64_MAX, INT64_MIN

#if D_DESC_OPTIONS_BUILT


//==============================================================================
// 1.  THE dj_internal_desc_schema
//==============================================================================

// dj_internal_desc_rings
//   variable: the `ring` variable's names.
static const struct dj_option_env_name dj_internal_desc_rings[] =
{
    { "name",     (int64_t)D_DESC_RING_NAME     },
    { "line",     (int64_t)D_DESC_RING_LINE     },
    { "sentence", (int64_t)D_DESC_RING_SENTENCE },
    { "detailed", (int64_t)D_DESC_RING_DETAILED }
};

// dj_internal_desc_layer_names
//   variable: the `layers` variable's names: each layer, and sets.
static const struct dj_option_env_name dj_internal_desc_layer_names[] =
{
    { "none",       0x000                                      },
    { "identity",   (int64_t)1 << D_DESC_LAYER_IDENTITY        },
    { "type",       (int64_t)1 << D_DESC_LAYER_TYPE            },
    { "state",      (int64_t)1 << D_DESC_LAYER_STATE           },
    { "intent",     (int64_t)1 << D_DESC_LAYER_INTENT          },
    { "policy",     (int64_t)1 << D_DESC_LAYER_POLICY          },
    { "health",     (int64_t)1 << D_DESC_LAYER_HEALTH          },
    { "provenance", (int64_t)1 << D_DESC_LAYER_PROVENANCE      },
    { "contents",   (int64_t)1 << D_DESC_LAYER_CONTENTS        },
    { "cost",       (int64_t)1 << D_DESC_LAYER_COST            },
    { "all",        0x1FF                                      }
};

// dj_internal_desc_styles
//   variable: desc.style's choices. A variable's names are a slice of its
// array, and the choices the knobs left out the rest, so they are refused by
// name.
static const struct dj_option_env_name dj_internal_desc_styles[] =
{
    { "units", (int64_t)D_DESC_STYLE_UNITS },
    { "facts", (int64_t)D_DESC_STYLE_FACTS }
};

// dj_internal_desc_forms
//   variable: desc.form's choices, a slice of them built, as
// dj_internal_desc_styles's are.
static const struct dj_option_env_name dj_internal_desc_forms[] =
{
    { "facts", (int64_t)D_DESC_FORM_FACTS },
    { "text",  (int64_t)D_DESC_FORM_TEXT  }
};

// dj_internal_desc_formats
//   variable: desc.format's choices, a slice of them built, as
// dj_internal_desc_styles's are.
static const struct dj_option_env_name dj_internal_desc_formats[] =
{
    { "text", (int64_t)D_DESC_FORMAT_TEXT },
    { "json", (int64_t)D_DESC_FORMAT_JSON }
};

// dj_internal_desc_texts
//   variable: desc.text's choices.
static const struct dj_option_env_name dj_internal_desc_texts[] =
{
    { "report", (int64_t)D_DESC_TEXT_REPORT },
    { "line",   (int64_t)D_DESC_TEXT_LINE   }
};

// dj_internal_desc_integers
//   variable: how describe's JSON writes integers: desc.json_integers's
// choices.
static const struct dj_option_env_name dj_internal_desc_integers[] =
{
    { "number", 0 }, { "string", 1 }
};

// dj_internal_desc_nonfinites
//   variable: how describe's JSON writes NaN and the infinities:
// desc.json_nonfinite's choices.
static const struct dj_option_env_name dj_internal_desc_nonfinites[] =
{
    { "null", 0 }, { "string", 1 }
};

// dj_internal_desc_json_utf8s
//   variable: what describe's JSON does with invalid UTF-8 (D_DESC_JSON_UTF8_*
// of desc_machines.h; the log's decision 52).
static const struct dj_option_env_name dj_internal_desc_json_utf8s[] =
{
    { "stream", 0 }, { "replace", 1 }, { "refuse", 2 }
};

// dj_internal_desc_ties, dj_internal_desc_tie_offers
//   constants: what a session does with a tie (desc_session.h's
// D_DESC_TIES_*), and whether a reading the rules set aside is offered.
static const struct dj_option_env_name dj_internal_desc_ties[] =
{
    { "refuse", 0 }, { "resolve", 1 }
};

static const struct dj_option_env_name dj_internal_desc_tie_offers[] =
{
    { "chosen", 0 }, { "all", 1 }
};

static const struct dj_option_env_name dj_internal_desc_clarifies[] =
{
    { "off", 0 }, { "ask", 1 }
};

// dj_internal_desc_on_offs, dj_internal_desc_check_alls
//   constants: a session's setting off or on (desc.fold, desc.noun_is,
// desc.lr_exact, desc.grammar_strict, desc.meant), and what a pack's check
// says (desc.check_all); DS156 A, DS99 A.
static const struct dj_option_env_name dj_internal_desc_on_offs[] =
{
    { "off", 0 }, { "on", 1 }
};

static const struct dj_option_env_name dj_internal_desc_check_alls[] =
{
    { "first", 0 }, { "every", 1 }
};

// dj_internal_desc_languages
//   constant: desc.language's choices, by their tags, a slice of them built,
// as dj_internal_desc_styles's are (DS127 A).
static const struct dj_option_env_name dj_internal_desc_languages[] =
{
    { "en", (int64_t)D_DESC_LANGUAGE_ENGLISH },
    { "fr", (int64_t)D_DESC_LANGUAGE_FRENCH  }
};

// D_INTERNAL_DESC_LANGUAGES_BUILT
//   macro: desc.language's built names and its unbuilt ones, as a row's
// names, name_count, unbuilt and unbuilt_count: English and French as the
// knobs build them.
#if ( (D_CFG_DESC_ENGLISH) &&                                                  \
      (D_CFG_DESC_FRENCH) )
    #define D_INTERNAL_DESC_LANGUAGES_BUILT                                    \
        dj_internal_desc_languages, 2u, NULL, 0u
#elif D_CFG_DESC_ENGLISH
    #define D_INTERNAL_DESC_LANGUAGES_BUILT                                    \
        dj_internal_desc_languages, 1u, dj_internal_desc_languages + 1, 1u
#elif D_CFG_DESC_FRENCH
    #define D_INTERNAL_DESC_LANGUAGES_BUILT                                    \
        dj_internal_desc_languages + 1, 1u, dj_internal_desc_languages, 1u
#else
    #define D_INTERNAL_DESC_LANGUAGES_BUILT                                    \
        NULL, 0u, dj_internal_desc_languages, 2u
#endif

// D_INTERNAL_DESC_STYLES_BUILT
//   macro: desc.style's built names and its unbuilt ones, as a row's names,
// name_count, unbuilt and unbuilt_count: units and facts as the knobs build
// them.
#if ( (D_CFG_DESC_UNITS) &&                                                    \
      (D_CFG_DESC_FACTS) )
    #define D_INTERNAL_DESC_STYLES_BUILT  dj_internal_desc_styles, 2u, NULL, 0u
#elif D_CFG_DESC_UNITS
    #define D_INTERNAL_DESC_STYLES_BUILT                                       \
        dj_internal_desc_styles, 1u, dj_internal_desc_styles + 1, 1u
#elif D_CFG_DESC_FACTS
    #define D_INTERNAL_DESC_STYLES_BUILT                                       \
        dj_internal_desc_styles + 1, 1u, dj_internal_desc_styles, 1u
#else
    #define D_INTERNAL_DESC_STYLES_BUILT  NULL, 0u, dj_internal_desc_styles, 2u
#endif

// D_INTERNAL_DESC_FORMS_BUILT
//   macro: desc.form's built names and its unbuilt ones, as a row's names,
// name_count, unbuilt and unbuilt_count: text only when D_CFG_DESC_TEXT builds
// it.
#if D_CFG_DESC_TEXT
    #define D_INTERNAL_DESC_FORMS_BUILT  dj_internal_desc_forms, 2u, NULL, 0u
#else
    #define D_INTERNAL_DESC_FORMS_BUILT                                        \
        dj_internal_desc_forms, 1u, dj_internal_desc_forms + 1, 1u
#endif

// D_INTERNAL_DESC_FORMATS_BUILT
//   macro: desc.format's built names and its unbuilt ones, as a row's names,
// name_count, unbuilt and unbuilt_count: text and json as D_CFG_DESC_MACHINES
// builds their machines.
#if ((D_CFG_DESC_MACHINES & 0x3) == 0x3)
    #define D_INTERNAL_DESC_FORMATS_BUILT                                      \
        dj_internal_desc_formats, 2u, NULL, 0u
#elif ((D_CFG_DESC_MACHINES & 0x3) == 0x1)
    #define D_INTERNAL_DESC_FORMATS_BUILT                                      \
        dj_internal_desc_formats, 1u, dj_internal_desc_formats + 1, 1u
#elif ((D_CFG_DESC_MACHINES & 0x3) == 0x2)
    #define D_INTERNAL_DESC_FORMATS_BUILT                                      \
        dj_internal_desc_formats + 1, 1u, dj_internal_desc_formats, 1u
#else
    #define D_INTERNAL_DESC_FORMATS_BUILT                                      \
        NULL, 0u, dj_internal_desc_formats, 2u
#endif

// D_INTERNAL_DESC_CHOICE_ROW
//   macro: a CHOICE row of describe's, its names those built, its default a
// knob, named in the row.
// A macro, so that it can stand in a static table's initialiser.
#define D_INTERNAL_DESC_CHOICE_ROW(name, built, knob, help)                    \
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_CHOICE,                                 \
                     name,                                                     \
                     built,                                                    \
                     NULL,                                                     \
                     (int64_t)(knob),                                          \
                     INT64_MIN,                                                \
                     INT64_MAX,                                                \
                     0.0,                                                      \
                     NULL,                                                     \
                     #knob,                                                    \
                     help)

// dj_internal_desc_schema
//   variable: the djin's variables, in D_DESC_VAR_*'s order, their defaults
// the knobs.
static const struct dj_option_env_var dj_internal_desc_schema[D_DESC_VARS] =
{
    D_OPTION_ENV_CHOICE_KNOB("ring",
                             dj_internal_desc_rings,
                             D_CFG_DESC_RING,
                             "how much a description says: name, line, "
                             "sentence or detailed"),
    D_OPTION_ENV_FLAGS_KNOB("layers",
                            dj_internal_desc_layer_names,
                            D_CFG_DESC_LAYERS,
                            "the layers a description shows"),
    D_INTERNAL_DESC_CHOICE_ROW("style",
                               D_INTERNAL_DESC_STYLES_BUILT,
                               D_CFG_DESC_STYLE,
                               "how describe writes: units (prose) or facts"),
    D_INTERNAL_DESC_CHOICE_ROW("form",
                               D_INTERNAL_DESC_FORMS_BUILT,
                               D_CFG_DESC_FORM,
                               "the describer run when there are both: "
                               "facts or text"),
    D_INTERNAL_DESC_CHOICE_ROW("format",
                               D_INTERNAL_DESC_FORMATS_BUILT,
                               D_CFG_DESC_FORMAT,
                               "the machine facts are written by: text or "
                               "json"),
    D_OPTION_ENV_CHOICE_KNOB("text",
                             dj_internal_desc_texts,
                             D_CFG_DESC_TEXT_PRESET,
                             "the text machine's preset: report or line"),
    D_OPTION_ENV_CHOICE_KNOB("json_integers",
                             dj_internal_desc_integers,
                             D_CFG_DESC_JSON_INTEGERS,
                             "integers in describe's JSON: number or string"),
    D_OPTION_ENV_CHOICE_KNOB("json_nonfinite",
                             dj_internal_desc_nonfinites,
                             D_CFG_DESC_JSON_NONFINITE,
                             "NaN and infinities in describe's JSON: null or "
                             "string"),
    D_OPTION_ENV_CHOICE_KNOB("json_utf8",
                             dj_internal_desc_json_utf8s,
                             D_CFG_DESC_JSON_UTF8,
                             "invalid UTF-8 in describe's JSON: as the stream "
                             "says, replace, or refuse"),
    D_OPTION_ENV_CHOICE_KNOB("ties",
                             dj_internal_desc_ties,
                             D_CFG_DESC_TIES,
                             "what a session does with readings that mean "
                             "different things at the best cost: refuse "
                             "them, or resolve them by tie_rules"),
    D_OPTION_ENV_TEXT_KNOB("tie_rules",
                           D_CFG_DESC_TIE_RULES,
                           "the rules that resolve a tie, in order, joined "
                           "by commas: near, far, fewer, more, shallow, "
                           "deep, order, rank, known, heard, machine, first"),
    D_OPTION_ENV_CHOICE_KNOB("tie_offer",
                             dj_internal_desc_tie_offers,
                             D_CFG_DESC_TIE_OFFER,
                             "whether a reading the rules set aside is "
                             "offered once those before it are refused: "
                             "chosen (never) or all"),
    D_OPTION_ENV_TEXT_KNOB("tree",
                           D_CFG_DESC_TREE,
                           "the tree whose res/desc/<tag>/ lexicons desc's "
                           "sessions read over the built-in ones; none by "
                           "default"),
    D_OPTION_ENV_INT_RANGE_KNOB("frame_phrases",
                                D_CFG_DESC_FRAME_PHRASES,
                                1,
                                D_CFG_DESC_FRAME_PHRASES,
                                "the most phrases a verb's frame may list in "
                                "the lexicons read from files, a tree's and "
                                "the form's line; the build's most by default"),
    D_OPTION_ENV_CHOICE_KNOB("clarify",
                             dj_internal_desc_clarifies,
                             D_CFG_DESC_CLARIFY,
                             "what a session does with a sentence offered to "
                             "several receivers that could mean more than "
                             "one thing: refuse it (off), or ask which is "
                             "meant"),
    D_OPTION_ENV_INT_RANGE_KNOB("clarify_list",
                                D_CFG_DESC_CLARIFY_LIST,
                                0,
                                255,
                                "where a session asks, a question about "
                                "fewer things than this is answered for "
                                "each instead; 0, never, by default"),
    D_OPTION_ENV_CHOICE_KNOB("fold",
                             dj_internal_desc_on_offs,
                             D_CFG_DESC_FOLD,
                             "whether a session's readings fold a variant's "
                             "meaning into its fact's: off or on"),
    D_OPTION_ENV_CHOICE_KNOB("noun_is",
                             dj_internal_desc_on_offs,
                             D_CFG_DESC_NOUN_IS,
                             "whether a word's 's reads as is as well as the "
                             "possessive: off or on"),
    D_OPTION_ENV_CHOICE_KNOB("check_all",
                             dj_internal_desc_check_alls,
                             D_CFG_DESC_CHECK_ALL,
                             "what a pack's check says: the first finding "
                             "that fails, or every"),
    D_OPTION_ENV_CHOICE_KNOB("lr_exact",
                             dj_internal_desc_on_offs,
                             D_CFG_DESC_LR_EXACT,
                             "whether the reader's tables are built with the "
                             "exact pass: off or on"),
    D_OPTION_ENV_INT_RANGE_KNOB("lr_budget",
                                D_CFG_DESC_LR_BUDGET,
                                0,
                                INT32_MAX,
                                "the most LR items the reader's tables may "
                                "hold, past which a session reads with the "
                                "chart reader; 0, parsegen's cap, by default"),
    D_OPTION_ENV_CHOICE_KNOB("grammar_strict",
                             dj_internal_desc_on_offs,
                             D_CFG_DESC_GRAMMAR_STRICT,
                             "whether a grammar text that makes a conflict "
                             "no line declares is refused: off or on"),
    D_INTERNAL_DESC_CHOICE_ROW("language",
                               D_INTERNAL_DESC_LANGUAGES_BUILT,
                               D_CFG_DESC_LANGUAGE,
                               "the language desc's djin makes its sessions "
                               "on, and so the one its form asks about a "
                               "word in: en or fr"),
    D_OPTION_ENV_CHOICE_KNOB("meant",
                             dj_internal_desc_on_offs,
                             D_CFG_DESC_MEANT,
                             "whether a sentence is said back as what it was "
                             "taken to mean, before the reply: off or on")
};


//==============================================================================
// 2.  THE DJIN
//==============================================================================

// D_INTERNAL_DESC_DJIN_TEXT
//   constant: the bytes the djin keeps for its texts: the tie rules' and the
// tree's path, each source's copy.
#define D_INTERNAL_DESC_DJIN_TEXT  (D_CFG_DESC_TIE_TEXT + D_CFG_DESC_TREE_TEXT)

// dj_internal_desc_djin_storage
//   struct: the djin's storage: its bindings, its variables, and the room for
// its texts.
D_OPTION_ENV_DECLARE(dj_internal_desc_djin_storage,
                     D_CFG_DESC_BINDINGS,
                     D_DESC_VARS,
                     D_INTERNAL_DESC_DJIN_TEXT);

// dj_internal_desc_djin_state
//   struct: the djin: its frame, its storage, and its scopes' names, one per
// declared type.
struct dj_internal_desc_djin_state
{
    struct dj_option_env                 frame;
    struct dj_internal_desc_djin_storage storage;
    const char*                          scopes[D_CFG_DESC_SCOPES];
};

// dj_internal_desc_djin
//   variable: the djin "desc", its variables declared by its initialiser -
// what d_option_env_declare_all would leave - so it is ready before the
// program runs. It has no scopes until a type is declared.
static struct dj_internal_desc_djin_state dj_internal_desc_djin =
{
    .frame =
    {
        .set =
        {
            .options        = dj_internal_desc_djin.storage.option_block,
            .values         = (unsigned char*)
                                  dj_internal_desc_djin.storage.value_block,
            .count          = 0u,
            .capacity       = (uint32_t)D_CFG_DESC_BINDINGS,
            .value_used     = 0u,
            .value_capacity = (uint32_t)(sizeof(uint64_t) *
                                         D_CFG_DESC_BINDINGS)
        },
        .vars          = dj_internal_desc_djin.storage.var_block,
        .scopes        = (const char* const*)dj_internal_desc_djin.scopes,
        .name          = "desc",
        .text          = dj_internal_desc_djin.storage.text_block,
        .text_capacity = (uint32_t)D_INTERNAL_DESC_DJIN_TEXT,
        .var_count     = (uint32_t)D_DESC_VARS,
        .var_capacity  = (uint32_t)D_DESC_VARS,
        .scope_count   = 0u
    },
    .storage =
    {
        .var_block =
        {
            &dj_internal_desc_schema[D_DESC_VAR_RING],
            &dj_internal_desc_schema[D_DESC_VAR_LAYERS],
            &dj_internal_desc_schema[D_DESC_VAR_STYLE],
            &dj_internal_desc_schema[D_DESC_VAR_FORM],
            &dj_internal_desc_schema[D_DESC_VAR_FORMAT],
            &dj_internal_desc_schema[D_DESC_VAR_TEXT],
            &dj_internal_desc_schema[D_DESC_VAR_JSON_INTEGERS],
            &dj_internal_desc_schema[D_DESC_VAR_JSON_NONFINITE],
            &dj_internal_desc_schema[D_DESC_VAR_JSON_UTF8],
            &dj_internal_desc_schema[D_DESC_VAR_TIES],
            &dj_internal_desc_schema[D_DESC_VAR_TIE_RULES],
            &dj_internal_desc_schema[D_DESC_VAR_TIE_OFFER],
            &dj_internal_desc_schema[D_DESC_VAR_TREE],
            &dj_internal_desc_schema[D_DESC_VAR_FRAME_PHRASES],
            &dj_internal_desc_schema[D_DESC_VAR_CLARIFY],
            &dj_internal_desc_schema[D_DESC_VAR_CLARIFY_LIST],
            &dj_internal_desc_schema[D_DESC_VAR_FOLD],
            &dj_internal_desc_schema[D_DESC_VAR_NOUN_IS],
            &dj_internal_desc_schema[D_DESC_VAR_CHECK_ALL],
            &dj_internal_desc_schema[D_DESC_VAR_LR_EXACT],
            &dj_internal_desc_schema[D_DESC_VAR_LR_BUDGET],
            &dj_internal_desc_schema[D_DESC_VAR_GRAMMAR_STRICT],
            &dj_internal_desc_schema[D_DESC_VAR_LANGUAGE],
            &dj_internal_desc_schema[D_DESC_VAR_MEANT]
        }
    }
};

/*
d_desc_djin
  The djin's frame, static: its variables, their schema, and the scopes its
types declared.
*/
struct dj_option_env*
d_desc_djin(void)
{
    return &dj_internal_desc_djin.frame;
}

/*
d_desc_register
  Adds the djin's frame to the registry given, else to the process's.
*/
struct dj_option_result
d_desc_register(
    struct dj_option_env_registry* _registry
)
{
    return d_option_env_registry_add((_registry != NULL)
                                         ? _registry
                                         : d_option_env_registry(),
                                     &dj_internal_desc_djin.frame);
}

/**
 * @brief Whether a name is an identifier, as a scope's must be.
 *
 * @param[in] _name  the name, or null.
 * @return 1 when it is; else 0, for null and the empty name too.
 */
static
int
d_internal_desc_identifier(
    const char* _name
)
{
    // no name, an empty one, or one that begins with a digit
    if ( (_name == NULL)     ||
         (_name[0] == '\0')  ||
         ( (_name[0] >= '0') &&
           (_name[0] <= '9') ) )
    {
        return 0;
    }

    // each character: a letter, a digit or an underscore
    for (const char* at = _name; *at != '\0'; ++at)
    {
        if ( !( ( (*at >= 'a') &&
                  (*at <= 'z') )  ||
                ( (*at >= 'A') &&
                  (*at <= 'Z') )  ||
                ( (*at >= '0') &&
                  (*at <= '9') )  ||
                (*at == '_') ) )
        {
            return 0;
        }
    }

    return 1;
}

/*
d_desc_declare
  Adds the type's name to the djin's scopes, so that its variables may be set
for it alone. A name already there is declared already; a name that is not an
identifier, or one past D_CFG_DESC_SCOPES, is refused.
*/
int
d_desc_declare(
    const struct dj_desc_type* _type
)
{
    struct dj_internal_desc_djin_state* djin  = &dj_internal_desc_djin;
    uint32_t                      count = djin->frame.scope_count;

    // no type, or one whose name is no identifier
    if ( (_type == NULL) ||
         (d_internal_desc_identifier(_type->name) == 0) )
    {
        return -1;
    }

    // each scope declared, for this one
    for (uint32_t index = 0u; index < count; ++index)
    {
        // declared already
        if (strcmp(djin->scopes[index],
                   _type->name) == 0)
        {
            return 0;
        }
    }

    // no room for another
    if (count >= (uint32_t)D_CFG_DESC_SCOPES)
    {
        return -1;
    }

    djin->scopes[count] = _type->name;

    return d_option_env_set_scopes(&djin->frame,
                                   (const char* const*)djin->scopes,
                                   count + 1u).is_ok ? 0 : -1;
}

/**
 * @brief Reads one of the djin's variables: in the type's scope when the type
 *        was declared, else globally.
 *
 * @param[in] _type   the type, or null for globally.
 * @param[in] _var    the variable's place, D_DESC_VAR_*.
 * @param[in] _count  the variable's choices.
 * @param[in] _knob   the knob's value, the default.
 * @return the value; the knob's for a value outside [0, _count).
 */
static
uint32_t
d_internal_desc_option(
    const struct dj_desc_type* _type,
    uint32_t                   _var,
    uint32_t                   _count,
    uint32_t                   _knob
)
{
    const struct dj_option_env* frame = &dj_internal_desc_djin.frame;
    uint32_t                    scope = D_OPTION_ENV_GLOBAL;
    struct dj_option_result     found = { 0 };

    // a type: its scope
    if ( (_type != NULL) &&
         (_type->name != NULL) )
    {
        found = d_option_env_find_scope(frame,
                                        _type->name,
                                        strlen(_type->name));

        // found: that scope
        if (found.is_ok)
        {
            scope = found.payload.value;
        }
    }

    const int64_t value = d_option_env_int(frame,
                                           scope,
                                           D_OPTION_ENV_ID(frame->depth,
                                                           _var));

    return ( (value >= 0) &&
             (value < (int64_t)_count) ) ? (uint32_t)value
                                                         : _knob;
}

/*
d_desc_option_ring
  Reads desc.ring in the type's scope, where the type was declared, else
globally, through d_internal_desc_option; a value outside its D_DESC_RING_COUNT
choices is D_CFG_DESC_RING's.
*/
uint32_t
d_desc_option_ring(
    const struct dj_desc_type* _type
)
{
    return d_internal_desc_option(_type,
                                  D_DESC_VAR_RING,
                                  D_DESC_RING_COUNT,
                                  (uint32_t)D_CFG_DESC_RING);
}

/*
d_desc_option_style
  Reads desc.style in the type's scope, where the type was declared, else
globally, through d_internal_desc_option; a value outside its two choices is
D_CFG_DESC_STYLE's.
*/
uint32_t
d_desc_option_style(
    const struct dj_desc_type* _type
)
{
    return d_internal_desc_option(_type,
                                  D_DESC_VAR_STYLE,
                                  2u,
                                  (uint32_t)D_CFG_DESC_STYLE);
}

/*
d_desc_option_form
  Reads desc.form in the type's scope, where the type was declared, else
globally, through d_internal_desc_option; a value outside its two choices is
D_CFG_DESC_FORM's.
*/
uint32_t
d_desc_option_form(
    const struct dj_desc_type* _type
)
{
    return d_internal_desc_option(_type,
                                  D_DESC_VAR_FORM,
                                  2u,
                                  (uint32_t)D_CFG_DESC_FORM);
}

/*
d_desc_option_format
  Reads desc.format in the type's scope, where the type was declared, else
globally, through d_internal_desc_option; a value outside its two choices is
D_CFG_DESC_FORMAT's.
*/
uint32_t
d_desc_option_format(
    const struct dj_desc_type* _type
)
{
    return d_internal_desc_option(_type,
                                  D_DESC_VAR_FORMAT,
                                  2u,
                                  (uint32_t)D_CFG_DESC_FORMAT);
}

/*
d_desc_option_text
  Reads desc.text in the type's scope, where the type was declared, else
globally, through d_internal_desc_option; a value outside its two choices is
D_CFG_DESC_TEXT_PRESET's.
*/
uint32_t
d_desc_option_text(
    const struct dj_desc_type* _type
)
{
    return d_internal_desc_option(_type,
                                  D_DESC_VAR_TEXT,
                                  2u,
                                  (uint32_t)D_CFG_DESC_TEXT_PRESET);
}

/*
d_desc_option_json_integers
  Reads desc.json_integers in the type's scope, where the type was declared,
else globally, through d_internal_desc_option; a value outside its two choices
is D_CFG_DESC_JSON_INTEGERS's.
*/
uint32_t
d_desc_option_json_integers(
    const struct dj_desc_type* _type
)
{
    return d_internal_desc_option(_type,
                                  D_DESC_VAR_JSON_INTEGERS,
                                  2u,
                                  (uint32_t)D_CFG_DESC_JSON_INTEGERS);
}

/*
d_desc_option_json_nonfinite
  Reads desc.json_nonfinite in the type's scope, where the type was declared,
else globally, through d_internal_desc_option; a value outside its two choices
is D_CFG_DESC_JSON_NONFINITE's.
*/
uint32_t
d_desc_option_json_nonfinite(
    const struct dj_desc_type* _type
)
{
    return d_internal_desc_option(_type,
                                  D_DESC_VAR_JSON_NONFINITE,
                                  2u,
                                  (uint32_t)D_CFG_DESC_JSON_NONFINITE);
}

/*
d_desc_option_json_utf8
  Reads desc.json_utf8 in the type's scope, where the type was declared, else
globally, through d_internal_desc_option; a value outside its three choices is
D_CFG_DESC_JSON_UTF8's.
*/
uint32_t
d_desc_option_json_utf8(
    const struct dj_desc_type* _type
)
{
    return d_internal_desc_option(_type,
                                  D_DESC_VAR_JSON_UTF8,
                                  3u,
                                  (uint32_t)D_CFG_DESC_JSON_UTF8);
}

/*
d_desc_option_layers
  Reads desc.layers globally: a type has no layers of its own. Bits past the
nine layers are dropped.
*/
uint32_t
d_desc_option_layers(void)
{
    const struct dj_option_env* frame = &dj_internal_desc_djin.frame;

    return (uint32_t)d_option_env_int(frame,
                                      D_OPTION_ENV_GLOBAL,
                                      D_OPTION_ENV_ID(frame->depth,
                                                      D_DESC_VAR_LAYERS)) &
           (uint32_t)D_DESC_LAYERS_ALL;
}

/*
d_desc_option_ties
  desc.ties, in the global scope, else D_CFG_DESC_TIES.
*/
uint32_t
d_desc_option_ties(void)
{
    return d_internal_desc_option(NULL,
                                  D_DESC_VAR_TIES,
                                  2u,
                                  (uint32_t)D_CFG_DESC_TIES);
}

/*
d_desc_option_tie_rules
  desc.tie_rules' text, in the global scope, else D_CFG_DESC_TIE_RULES.
*/
const char*
d_desc_option_tie_rules(void)
{
    const struct dj_option_env* frame = &dj_internal_desc_djin.frame;

    const char* text = d_option_env_text(frame,
                                         D_OPTION_ENV_GLOBAL,
                                         D_OPTION_ENV_ID(frame->depth,
                                                         D_DESC_VAR_TIE_RULES));

    return (text != NULL) ? text : D_CFG_DESC_TIE_RULES;
}

/*
d_desc_option_tie_offer
  desc.tie_offer, in the global scope, else D_CFG_DESC_TIE_OFFER.
*/
uint32_t
d_desc_option_tie_offer(void)
{
    return d_internal_desc_option(NULL,
                                  D_DESC_VAR_TIE_OFFER,
                                  2u,
                                  (uint32_t)D_CFG_DESC_TIE_OFFER);
}

/*
d_desc_option_tree
  desc.tree's text, in the global scope, else D_CFG_DESC_TREE.
*/
const char*
d_desc_option_tree(void)
{
    const struct dj_option_env* frame = &dj_internal_desc_djin.frame;
    const char*                 text  =
        d_option_env_text(frame,
                          D_OPTION_ENV_GLOBAL,
                          D_OPTION_ENV_ID(frame->depth,
                                          D_DESC_VAR_TREE));

    return (text != NULL) ? text : D_CFG_DESC_TREE;
}

/*
d_desc_option_frame_phrases
  desc.frame_phrases, in the global scope; D_CFG_DESC_FRAME_PHRASES for a value
outside 1 to it, which its row does not let be set.
*/
uint32_t
d_desc_option_frame_phrases(void)
{
    const struct dj_option_env* frame = &dj_internal_desc_djin.frame;
    const int64_t               value =
        d_option_env_int(frame,
                         D_OPTION_ENV_GLOBAL,
                         D_OPTION_ENV_ID(frame->depth,
                                         D_DESC_VAR_FRAME_PHRASES));

    return ( (value >= 1) &&
             (value <= (int64_t)D_CFG_DESC_FRAME_PHRASES) )
               ? (uint32_t)value
               : (uint32_t)D_CFG_DESC_FRAME_PHRASES;
}

/*
d_desc_option_clarify
  desc.clarify, in the global scope, else D_CFG_DESC_CLARIFY.
*/
uint32_t
d_desc_option_clarify(void)
{
    return d_internal_desc_option(NULL,
                                  D_DESC_VAR_CLARIFY,
                                  2u,
                                  (uint32_t)D_CFG_DESC_CLARIFY);
}

/*
d_desc_option_clarify_list
  desc.clarify_list, in the global scope; D_CFG_DESC_CLARIFY_LIST for a value
outside 0 to 255, which its row does not let be set.
*/
uint32_t
d_desc_option_clarify_list(void)
{
    const struct dj_option_env* frame = &dj_internal_desc_djin.frame;
    const int64_t               value =
        d_option_env_int(frame,
                         D_OPTION_ENV_GLOBAL,
                         D_OPTION_ENV_ID(frame->depth,
                                         D_DESC_VAR_CLARIFY_LIST));

    return ( (value >= 0) &&
             (value <= 255) )
               ? (uint32_t)value
               : (uint32_t)D_CFG_DESC_CLARIFY_LIST;
}

/*
d_desc_option_fold
  desc.fold, in the global scope, else D_CFG_DESC_FOLD.
*/
uint32_t
d_desc_option_fold(void)
{
    return d_internal_desc_option(NULL,
                                  D_DESC_VAR_FOLD,
                                  2u,
                                  (uint32_t)D_CFG_DESC_FOLD);
}

/*
d_desc_option_noun_is
  desc.noun_is, in the global scope, else D_CFG_DESC_NOUN_IS.
*/
uint32_t
d_desc_option_noun_is(void)
{
    return d_internal_desc_option(NULL,
                                  D_DESC_VAR_NOUN_IS,
                                  2u,
                                  (uint32_t)D_CFG_DESC_NOUN_IS);
}

/*
d_desc_option_check_all
  desc.check_all, in the global scope, else D_CFG_DESC_CHECK_ALL.
*/
uint32_t
d_desc_option_check_all(void)
{
    return d_internal_desc_option(NULL,
                                  D_DESC_VAR_CHECK_ALL,
                                  2u,
                                  (uint32_t)D_CFG_DESC_CHECK_ALL);
}

/*
d_desc_option_lr_exact
  desc.lr_exact, in the global scope, else D_CFG_DESC_LR_EXACT.
*/
uint32_t
d_desc_option_lr_exact(void)
{
    return d_internal_desc_option(NULL,
                                  D_DESC_VAR_LR_EXACT,
                                  2u,
                                  (uint32_t)D_CFG_DESC_LR_EXACT);
}

/*
d_desc_option_lr_budget
  desc.lr_budget, in the global scope; D_CFG_DESC_LR_BUDGET for a value its row
does not let be set.
*/
uint32_t
d_desc_option_lr_budget(void)
{
    const struct dj_option_env* frame = &dj_internal_desc_djin.frame;
    const int64_t               value =
        d_option_env_int(frame,
                         D_OPTION_ENV_GLOBAL,
                         D_OPTION_ENV_ID(frame->depth,
                                         D_DESC_VAR_LR_BUDGET));

    return ( (value >= 0) &&
             (value <= (int64_t)INT32_MAX) )
               ? (uint32_t)value
               : (uint32_t)D_CFG_DESC_LR_BUDGET;
}

/*
d_desc_option_grammar_strict
  desc.grammar_strict, in the global scope, else D_CFG_DESC_GRAMMAR_STRICT.
*/
uint32_t
d_desc_option_grammar_strict(void)
{
    return d_internal_desc_option(NULL,
                                  D_DESC_VAR_GRAMMAR_STRICT,
                                  2u,
                                  (uint32_t)D_CFG_DESC_GRAMMAR_STRICT);
}

/*
d_desc_option_meant
  desc.meant, in the global scope, else D_CFG_DESC_MEANT.
*/
uint32_t
d_desc_option_meant(void)
{
    return d_internal_desc_option(NULL,
                                  D_DESC_VAR_MEANT,
                                  2u,
                                  (uint32_t)D_CFG_DESC_MEANT);
}

/*
d_desc_option_language
  desc.language, in the global scope, else D_CFG_DESC_LANGUAGE; English for a
language not built.
*/
uint32_t
d_desc_option_language(void)
{
    const uint32_t language =
        d_internal_desc_option(NULL,
                               D_DESC_VAR_LANGUAGE,
                               2u,
                               (uint32_t)D_CFG_DESC_LANGUAGE);

    return ( (language == D_DESC_LANGUAGE_FRENCH) &&
             (D_CFG_DESC_FRENCH) ) ? D_DESC_LANGUAGE_FRENCH
                                   : D_DESC_LANGUAGE_ENGLISH;
}

#else  // !D_DESC_OPTIONS_BUILT: the knobs decide alone

/*
d_desc_djin
  None: this build leaves the djin out.
*/
struct dj_option_env*
d_desc_djin(void)
{
    return NULL;
}

/*
d_desc_register
  Nothing to register.
*/
struct dj_option_result
d_desc_register(
    struct dj_option_env_registry* _registry
)
{
    (void)_registry;

    return d_option_fail((int32_t)D_OPTION_STATUS_INVALID_ARGUMENT);
}

/*
d_desc_declare
  Options are not built: there is nothing to declare, and any type is declared.
*/
int
d_desc_declare(
    const struct dj_desc_type* _type
)
{
    return (_type != NULL) ? 0 : -1;
}

/*
d_desc_option_ring
  Options are not built: it says D_CFG_DESC_RING, the knob, whatever the type.
*/
uint32_t
d_desc_option_ring(
    const struct dj_desc_type* _type
)
{
    (void)_type;

    return (uint32_t)D_CFG_DESC_RING;
}

/*
d_desc_option_layers
  Options are not built: it says D_CFG_DESC_LAYERS, the knob, whatever the
type.
*/
uint32_t
d_desc_option_layers(void)
{
    return (uint32_t)D_CFG_DESC_LAYERS;
}

/*
d_desc_option_style
  Options are not built: it says D_CFG_DESC_STYLE, the knob, whatever the type.
*/
uint32_t
d_desc_option_style(
    const struct dj_desc_type* _type
)
{
    (void)_type;

    return (uint32_t)D_CFG_DESC_STYLE;
}

/*
d_desc_option_form
  Options are not built: it says D_CFG_DESC_FORM, the knob, whatever the type.
*/
uint32_t
d_desc_option_form(
    const struct dj_desc_type* _type
)
{
    (void)_type;

    return (uint32_t)D_CFG_DESC_FORM;
}

/*
d_desc_option_format
  Options are not built: it says D_CFG_DESC_FORMAT, the knob, whatever the
type.
*/
uint32_t
d_desc_option_format(
    const struct dj_desc_type* _type
)
{
    (void)_type;

    return (uint32_t)D_CFG_DESC_FORMAT;
}

/*
d_desc_option_text
  Options are not built: it says D_CFG_DESC_TEXT_PRESET, the knob, whatever the
type.
*/
uint32_t
d_desc_option_text(
    const struct dj_desc_type* _type
)
{
    (void)_type;

    return (uint32_t)D_CFG_DESC_TEXT_PRESET;
}

/*
d_desc_option_json_integers
  Options are not built: it says D_CFG_DESC_JSON_INTEGERS, the knob, whatever
the type.
*/
uint32_t
d_desc_option_json_integers(
    const struct dj_desc_type* _type
)
{
    (void)_type;

    return (uint32_t)D_CFG_DESC_JSON_INTEGERS;
}

/*
d_desc_option_json_nonfinite
  Options are not built: it says D_CFG_DESC_JSON_NONFINITE, the knob, whatever
the type.
*/
uint32_t
d_desc_option_json_nonfinite(
    const struct dj_desc_type* _type
)
{
    (void)_type;

    return (uint32_t)D_CFG_DESC_JSON_NONFINITE;
}

/*
d_desc_option_json_utf8
  Options are not built: it says D_CFG_DESC_JSON_UTF8, the knob, whatever the
type.
*/
uint32_t
d_desc_option_json_utf8(
    const struct dj_desc_type* _type
)
{
    (void)_type;

    return (uint32_t)D_CFG_DESC_JSON_UTF8;
}

/*
d_desc_option_ties
  Without desc's djin: D_CFG_DESC_TIES.
*/
uint32_t
d_desc_option_ties(void)
{
    return (uint32_t)D_CFG_DESC_TIES;
}

/*
d_desc_option_tie_rules
  Without desc's djin: D_CFG_DESC_TIE_RULES.
*/
const char*
d_desc_option_tie_rules(void)
{
    return D_CFG_DESC_TIE_RULES;
}

/*
d_desc_option_tie_offer
  Without desc's djin: D_CFG_DESC_TIE_OFFER.
*/
uint32_t
d_desc_option_tie_offer(void)
{
    return (uint32_t)D_CFG_DESC_TIE_OFFER;
}

/*
d_desc_option_frame_phrases
  Without desc's djin: D_CFG_DESC_FRAME_PHRASES.
*/
uint32_t
d_desc_option_frame_phrases(void)
{
    return (uint32_t)D_CFG_DESC_FRAME_PHRASES;
}

/*
d_desc_option_tree
  Without desc's djin: D_CFG_DESC_TREE.
*/
const char*
d_desc_option_tree(void)
{
    return D_CFG_DESC_TREE;
}

/*
d_desc_option_clarify
  Without desc's djin: D_CFG_DESC_CLARIFY.
*/
uint32_t
d_desc_option_clarify(void)
{
    return (uint32_t)D_CFG_DESC_CLARIFY;
}

/*
d_desc_option_clarify_list
  Without desc's djin: D_CFG_DESC_CLARIFY_LIST.
*/
uint32_t
d_desc_option_clarify_list(void)
{
    return (uint32_t)D_CFG_DESC_CLARIFY_LIST;
}

/*
d_desc_option_fold
  Without desc's djin: D_CFG_DESC_FOLD.
*/
uint32_t
d_desc_option_fold(void)
{
    return (uint32_t)D_CFG_DESC_FOLD;
}

/*
d_desc_option_noun_is
  Without desc's djin: D_CFG_DESC_NOUN_IS.
*/
uint32_t
d_desc_option_noun_is(void)
{
    return (uint32_t)D_CFG_DESC_NOUN_IS;
}

/*
d_desc_option_check_all
  Without desc's djin: D_CFG_DESC_CHECK_ALL.
*/
uint32_t
d_desc_option_check_all(void)
{
    return (uint32_t)D_CFG_DESC_CHECK_ALL;
}

/*
d_desc_option_lr_exact
  Without desc's djin: D_CFG_DESC_LR_EXACT.
*/
uint32_t
d_desc_option_lr_exact(void)
{
    return (uint32_t)D_CFG_DESC_LR_EXACT;
}

/*
d_desc_option_lr_budget
  Without desc's djin: D_CFG_DESC_LR_BUDGET.
*/
uint32_t
d_desc_option_lr_budget(void)
{
    return (uint32_t)D_CFG_DESC_LR_BUDGET;
}

/*
d_desc_option_grammar_strict
  Without desc's djin: D_CFG_DESC_GRAMMAR_STRICT.
*/
uint32_t
d_desc_option_grammar_strict(void)
{
    return (uint32_t)D_CFG_DESC_GRAMMAR_STRICT;
}

/*
d_desc_option_meant
  Without desc's djin: D_CFG_DESC_MEANT.
*/
uint32_t
d_desc_option_meant(void)
{
    return (uint32_t)D_CFG_DESC_MEANT;
}

/*
d_desc_option_language
  Without desc's djin: D_CFG_DESC_LANGUAGE; English for a language not built.
*/
uint32_t
d_desc_option_language(void)
{
    return ( ((uint32_t)D_CFG_DESC_LANGUAGE == D_DESC_LANGUAGE_FRENCH) &&
             (D_CFG_DESC_FRENCH) ) ? D_DESC_LANGUAGE_FRENCH
                                   : D_DESC_LANGUAGE_ENGLISH;
}


#endif  // D_DESC_OPTIONS_BUILT
