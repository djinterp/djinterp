/*******************************************************************************
* djinterp [c][text]                                     number_to_string_djin.c
*
*   The number modules' six djins, declared by their initialisers so they are
* ready before the program runs, and d_nts_apply, which writes their values
* into the modules' program choices.
*
*
* path:      /src/djinterp/c/text/number_to_string_djin.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.25
*                                                            revised: 2026.12.01
*******************************************************************************/
#include "../../../../inc/djinterp/c/text/number_to_string_djin.h"  // header

#if RE_STD_HAS_INT64

// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../../inc/djinterp/c/option/option_env.h"  // rows, reads
#include "../../../../inc/djinterp/c/text/number_to_string_en.h"  // nts_*
#include "../../../../inc/djinterp/c/text/number_to_string_es.h"  // nts_es_*
#include "../../../../inc/djinterp/c/text/number_to_string_fr.h"  // nts_fr_*
#include "../../../../inc/djinterp/c/text/number_to_string_it.h"  // nts_it_*
#include "../../../../inc/djinterp/c/text/number_to_string_la.h"  // nts_la_*
#include "../../../../inc/djinterp/c/text/number_to_string_pt.h"  // nts_pt_*


//==============================================================================
// THE SCHEMAS
//==============================================================================

// D_INTERNAL_NTS_BINDINGS, D_INTERNAL_NTS_TEXT
//   constants: each djin's room: a binding per source for each of its five
// variables at most, and an arena it never needs, since none is text.
#define D_INTERNAL_NTS_BINDINGS  32u
#define D_INTERNAL_NTS_TEXT      16u

// D_INTERNAL_NTS_FLAG_ROW
//   macro: a flag, a bool whose default is its bit in the module's knob.
#define D_INTERNAL_NTS_FLAG_ROW(name, knob, bit, help)                         \
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_BOOL, name, NULL, 0u, NULL, 0u, NULL,   \
                     ((((knob) & (bit)) != 0) ? 1 : 0), INT64_MIN, INT64_MAX,  \
                     0.0, NULL, #knob, help)

static const struct dj_option_env_var SCHEMA_EN[3] =
{
    D_INTERNAL_NTS_FLAG_ROW("hyphens", D_CFG_NTS_EN_FLAGS, 1,
                            "hyphens in compounds: twenty-one"),
    D_INTERNAL_NTS_FLAG_ROW("commas", D_CFG_NTS_EN_FLAGS, 2,
                            "commas between groups of thousands"),
    D_INTERNAL_NTS_FLAG_ROW("and", D_CFG_NTS_EN_FLAGS, 4,
                            "\"and\" after hundreds: one hundred and one")
};

static const struct dj_option_env_var SCHEMA_ES[1] =
{
    D_INTERNAL_NTS_FLAG_ROW("group_dots", D_CFG_NTS_ES_FLAGS, 1,
                            "dots between thousands in abbreviations")
};

static const struct dj_option_env_var SCHEMA_FR[2] =
{
    D_INTERNAL_NTS_FLAG_ROW("hyphens", D_CFG_NTS_FR_FLAGS, 1,
                            "hyphens in compounds: vingt-et-un"),
    D_INTERNAL_NTS_FLAG_ROW("commas", D_CFG_NTS_FR_FLAGS, 2,
                            "commas between groups of thousands")
};

static const struct dj_option_env_var SCHEMA_IT[1] =
{
    D_INTERNAL_NTS_FLAG_ROW("group_dots", D_CFG_NTS_IT_FLAGS, 1,
                            "dots between thousands in abbreviations")
};

static const struct dj_option_env_var SCHEMA_PT[1] =
{
    D_INTERNAL_NTS_FLAG_ROW("group_dots", D_CFG_NTS_PT_FLAGS, 1,
                            "dots between thousands in abbreviations")
};

// LARGE_NAMES, FALLBACK_NAMES
//   constants: nts_la.large's forms, and the two its fallback may be.
static const struct dj_option_env_name LARGE_NAMES[] =
{
    { "digits",      (int64_t)NTS_LA_LARGE_DIGITS      },
    { "vinculum",    (int64_t)NTS_LA_LARGE_VINCULUM    },
    { "apostrophus", (int64_t)NTS_LA_LARGE_APOSTROPHUS },
    { "repeat",      (int64_t)NTS_LA_LARGE_REPEAT      },
    { "refuse",      (int64_t)NTS_LA_LARGE_REFUSE      }
};

static const struct dj_option_env_name FALLBACK_NAMES[] =
{
    { "digits", (int64_t)NTS_LA_LARGE_DIGITS },
    { "refuse", (int64_t)NTS_LA_LARGE_REFUSE }
};

static const struct dj_option_env_var SCHEMA_LA[5] =
{
    D_INTERNAL_NTS_FLAG_ROW("commas", D_CFG_NTS_LA_FLAGS, 1,
                            "commas between thousand-segments"),
    D_INTERNAL_NTS_FLAG_ROW("and", D_CFG_NTS_LA_FLAGS, 2,
                            "et in two-part compounds: viginti et unus"),
    D_OPTION_ENV_CHOICE_KNOB("large", LARGE_NAMES, D_CFG_NTS_LA_LARGE,
                             "an abbreviation past 3999: digits, vinculum, "
                             "apostrophus, repeat or refuse"),
    D_OPTION_ENV_CHOICE_KNOB("large_fallback", FALLBACK_NAMES,
                             D_CFG_NTS_LA_LARGE_FALLBACK,
                             "past a numeral form's reach: digits or refuse"),
    D_OPTION_ENV_INT_RANGE_KNOB("m_limit", D_CFG_NTS_LA_M_LIMIT, 4, 700,
                                "the most Ms repeat writes, 4 to 700")
};


//==============================================================================
// THE DJINS
//==============================================================================

// dj_internal_nts_storage_N
//   structs: a djin's storage, for N variables.
D_OPTION_ENV_DECLARE(dj_internal_nts_storage_1, D_INTERNAL_NTS_BINDINGS, 1u,
                     D_INTERNAL_NTS_TEXT);
D_OPTION_ENV_DECLARE(dj_internal_nts_storage_2, D_INTERNAL_NTS_BINDINGS, 2u,
                     D_INTERNAL_NTS_TEXT);
D_OPTION_ENV_DECLARE(dj_internal_nts_storage_3, D_INTERNAL_NTS_BINDINGS, 3u,
                     D_INTERNAL_NTS_TEXT);
D_OPTION_ENV_DECLARE(dj_internal_nts_storage_5, D_INTERNAL_NTS_BINDINGS, 5u,
                     D_INTERNAL_NTS_TEXT);

// D_INTERNAL_NTS_DJIN
//   macro: declares a djin and its storage of N variables.
#define D_INTERNAL_NTS_DJIN(n)                                                 \
    struct dj_internal_nts_djin_##n                                            \
    {                                                                          \
        struct dj_option_env              frame;                               \
        struct dj_internal_nts_storage_##n storage;                            \
    }

D_INTERNAL_NTS_DJIN(1);
D_INTERNAL_NTS_DJIN(2);
D_INTERNAL_NTS_DJIN(3);
D_INTERNAL_NTS_DJIN(5);

// D_INTERNAL_NTS_FRAME
//   macro: a djin's frame over its own storage, its variables declared.
#define D_INTERNAL_NTS_FRAME(owner_, label_, vars_)                            \
    {                                                                          \
        .set =                                                                 \
        {                                                                      \
            .options        = owner_.storage.option_block,                     \
            .values         = (unsigned char*)owner_.storage.value_block,      \
            .count          = 0u,                                              \
            .capacity       = (uint32_t)D_INTERNAL_NTS_BINDINGS,               \
            .value_used     = 0u,                                              \
            .value_capacity = (uint32_t)(sizeof(uint64_t) *                    \
                                         D_INTERNAL_NTS_BINDINGS)              \
        },                                                                     \
        .vars          = owner_.storage.var_block,                             \
        .scopes        = NULL,                                                 \
        .name          = label_,                                               \
        .text          = owner_.storage.text_block,                            \
        .text_capacity = (size_t)D_INTERNAL_NTS_TEXT,                          \
        .var_count     = (uint32_t)(vars_),                                    \
        .var_capacity  = (uint32_t)(vars_),                                    \
        .scope_count   = 0u                                                    \
    }

static struct dj_internal_nts_djin_3 d_internal_nts_en =
{
    .frame   = D_INTERNAL_NTS_FRAME(d_internal_nts_en, "nts_en", 3u),
    .storage = { .var_block = { &SCHEMA_EN[0], &SCHEMA_EN[1],
                                &SCHEMA_EN[2] } }
};

static struct dj_internal_nts_djin_1 d_internal_nts_es =
{
    .frame   = D_INTERNAL_NTS_FRAME(d_internal_nts_es, "nts_es", 1u),
    .storage = { .var_block = { &SCHEMA_ES[0] } }
};

static struct dj_internal_nts_djin_2 d_internal_nts_fr =
{
    .frame   = D_INTERNAL_NTS_FRAME(d_internal_nts_fr, "nts_fr", 2u),
    .storage = { .var_block = { &SCHEMA_FR[0], &SCHEMA_FR[1] } }
};

static struct dj_internal_nts_djin_1 d_internal_nts_it =
{
    .frame   = D_INTERNAL_NTS_FRAME(d_internal_nts_it, "nts_it", 1u),
    .storage = { .var_block = { &SCHEMA_IT[0] } }
};

static struct dj_internal_nts_djin_1 d_internal_nts_pt =
{
    .frame   = D_INTERNAL_NTS_FRAME(d_internal_nts_pt, "nts_pt", 1u),
    .storage = { .var_block = { &SCHEMA_PT[0] } }
};

static struct dj_internal_nts_djin_5 d_internal_nts_la =
{
    .frame   = D_INTERNAL_NTS_FRAME(d_internal_nts_la, "nts_la", 5u),
    .storage = { .var_block = { &SCHEMA_LA[0], &SCHEMA_LA[1], &SCHEMA_LA[2],
                                &SCHEMA_LA[3], &SCHEMA_LA[4] } }
};


//==============================================================================
// THE CALLS
//==============================================================================

struct dj_option_env*
d_nts_djin(
    int _id
)
{
    switch (_id)
    {
        case D_NTS_DJIN_EN: return &d_internal_nts_en.frame;
        case D_NTS_DJIN_ES: return &d_internal_nts_es.frame;
        case D_NTS_DJIN_FR: return &d_internal_nts_fr.frame;
        case D_NTS_DJIN_IT: return &d_internal_nts_it.frame;
        case D_NTS_DJIN_PT: return &d_internal_nts_pt.frame;
        case D_NTS_DJIN_LA: return &d_internal_nts_la.frame;
        default:            return NULL;
    }
}

struct dj_option_result
d_nts_register(
    struct dj_option_env_registry* _registry
)
{
    struct dj_option_env_registry* const registry =
        (_registry != NULL) ? _registry : d_option_env_registry();
    struct dj_option_result result = d_option_fail(
                                         D_OPTION_STATUS_INVALID_ARGUMENT);
    int                     id;

    for (id = 0; id < (int)D_NTS_DJINS; ++id)
    {
        result = d_option_env_registry_add(registry, d_nts_djin(id));

        if (!result.is_ok)
        {
            return result;
        }
    }

    return result;
}

/*
d_internal_nts_bool
  The djin's variable _var, a bool, read globally.
*/
static unsigned
d_internal_nts_bool(
    int      _id,
    uint32_t _var
)
{
    const struct dj_option_env* const frame = d_nts_djin(_id);

    return d_option_env_bool(frame, D_OPTION_ENV_GLOBAL,
                             D_OPTION_ENV_ID(frame->depth, _var)) ? 1u : 0u;
}

/*
d_internal_nts_int
  The djin's variable _var, a choice or an int, read globally.
*/
static int64_t
d_internal_nts_int(
    int      _id,
    uint32_t _var
)
{
    const struct dj_option_env* const frame = d_nts_djin(_id);

    return d_option_env_int(frame, D_OPTION_ENV_GLOBAL,
                            D_OPTION_ENV_ID(frame->depth, _var));
}

void
d_nts_apply(void)
{
    struct dj_nts_la_large large;

    nts_set_program_flags(
        (d_internal_nts_bool(D_NTS_DJIN_EN, 0u) * (unsigned)NTS_FLAG_HYPHENS) |
        (d_internal_nts_bool(D_NTS_DJIN_EN, 1u) * (unsigned)NTS_FLAG_COMMAS) |
        (d_internal_nts_bool(D_NTS_DJIN_EN, 2u) * (unsigned)NTS_FLAG_AND));
    nts_es_set_program_flags(d_internal_nts_bool(D_NTS_DJIN_ES, 0u) *
                             (unsigned)NTS_ES_FLAG_GROUP_DOTS);
    nts_fr_set_program_flags(
        (d_internal_nts_bool(D_NTS_DJIN_FR, 0u) *
         (unsigned)NTS_FR_FLAG_HYPHENS) |
        (d_internal_nts_bool(D_NTS_DJIN_FR, 1u) *
         (unsigned)NTS_FR_FLAG_COMMAS));
    nts_it_set_program_flags(d_internal_nts_bool(D_NTS_DJIN_IT, 0u) *
                             (unsigned)NTS_IT_FLAG_GROUP_DOTS);
    nts_pt_set_program_flags(d_internal_nts_bool(D_NTS_DJIN_PT, 0u) *
                             (unsigned)NTS_PT_FLAG_GROUP_DOTS);
    nts_la_set_program_flags(
        (d_internal_nts_bool(D_NTS_DJIN_LA, 0u) *
         (unsigned)NTS_LA_FLAG_COMMAS) |
        (d_internal_nts_bool(D_NTS_DJIN_LA, 1u) * (unsigned)NTS_LA_FLAG_ET));

    large.form     = (int)d_internal_nts_int(D_NTS_DJIN_LA, 2u);
    large.fallback = (int)d_internal_nts_int(D_NTS_DJIN_LA, 3u);
    large.m_limit  = (unsigned)d_internal_nts_int(D_NTS_DJIN_LA, 4u);
    (void)nts_la_set_program_large(&large);

    return;
}

#endif  // RE_STD_HAS_INT64
