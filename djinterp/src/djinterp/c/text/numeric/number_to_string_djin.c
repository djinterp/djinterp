/*******************************************************************************
* djinterp [text]                                        number_to_string_djin.c
*
* The number modules' six djins, and the calls behind number_to_string_djin.h.
*   The djins are declared by their initialisers, so they are ready before the
* program runs; d_nts_apply writes their values into the modules' program
* choices.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/text/numeric/number_to_string_djin.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.25
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_djin.h"  // corresponding header

#if RE_STD_HAS_INT64

// std
#include <stddef.h>  // NULL
// djinterp
#include "../../../../../inc/djinterp/c/option/option_env.h"  // rows, reads
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_en.h"  // nts_*
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_es.h"  // nts_es_*
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_fr.h"  // nts_fr_*
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_it.h"  // nts_it_*
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_la.h"  // nts_la_*
#include "../../../../../inc/djinterp/c/text/numeric/number_to_string_pt.h"  // nts_pt_*
#include "../../../../../inc/djinterp/config/c/text/numeric/cfg_number_to_string.h"  // D_CFG_NTS_EN_FLAGS
#include "../../../../../inc/djinterp/c/option/option_common.h"  // dj_option_result
#include "../../../../../inc/djinterp/c/option/option_env_registry.h"  // dj_option_env_registry
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // RE_STD_HAS_INT64


//==============================================================================
// 1.  THE SCHEMAS
//==============================================================================

// D_INTERNAL_NTS_BINDINGS
//   constant: each djin's room for bindings: one per source for each of its
// five variables at most.
#define D_INTERNAL_NTS_BINDINGS 32u

// D_INTERNAL_NTS_TEXT
//   constant: each djin's text arena, which it never needs, since none of its
// variables is text.
#define D_INTERNAL_NTS_TEXT 16u

// D_INTERNAL_NTS_FLAG_ROW
//   macro: a flag, a bool whose default is its bit in the module's knob.
#define D_INTERNAL_NTS_FLAG_ROW(name, knob, bit, help)                         \
    D_OPTION_ENV_ROW(D_OPTION_ENV_KIND_BOOL,                                   \
                     name,                                                     \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     0u,                                                       \
                     NULL,                                                     \
                     ((((knob) & (bit)) != 0) ? 1 : 0),                        \
                     INT64_MIN,                                                \
                     INT64_MAX,                                                \
                     0.0,                                                      \
                     NULL,                                                     \
                     #knob,                                                    \
                     help)

static const struct dj_option_env_var dj_internal_schema_en[3] =
{
    D_INTERNAL_NTS_FLAG_ROW("hyphens",
                            D_CFG_NTS_EN_FLAGS,
                            1,
                            "hyphens in compounds: twenty-one"),
    D_INTERNAL_NTS_FLAG_ROW("commas",
                            D_CFG_NTS_EN_FLAGS,
                            2,
                            "commas between groups of thousands"),
    D_INTERNAL_NTS_FLAG_ROW("and",
                            D_CFG_NTS_EN_FLAGS,
                            4,
                            "\"and\" after hundreds: one hundred and one")
};

static const struct dj_option_env_var dj_internal_schema_es[1] =
{
    D_INTERNAL_NTS_FLAG_ROW("group_dots",
                            D_CFG_NTS_ES_FLAGS,
                            1,
                            "dots between thousands in abbreviations")
};

static const struct dj_option_env_var dj_internal_schema_fr[2] =
{
    D_INTERNAL_NTS_FLAG_ROW("hyphens",
                            D_CFG_NTS_FR_FLAGS,
                            1,
                            "hyphens in compounds: vingt-et-un"),
    D_INTERNAL_NTS_FLAG_ROW("commas",
                            D_CFG_NTS_FR_FLAGS,
                            2,
                            "commas between groups of thousands")
};

static const struct dj_option_env_var dj_internal_schema_it[1] =
{
    D_INTERNAL_NTS_FLAG_ROW("group_dots",
                            D_CFG_NTS_IT_FLAGS,
                            1,
                            "dots between thousands in abbreviations")
};

static const struct dj_option_env_var dj_internal_schema_pt[1] =
{
    D_INTERNAL_NTS_FLAG_ROW("group_dots",
                            D_CFG_NTS_PT_FLAGS,
                            1,
                            "dots between thousands in abbreviations")
};

// dj_internal_large_names, dj_internal_fallback_names
//   constants: nts_la.large's forms, and the two its fallback may be.
static const struct dj_option_env_name dj_internal_large_names[] =
{
    { "digits",      (int64_t)D_NTS_LA_LARGE_DIGITS      },
    { "vinculum",    (int64_t)D_NTS_LA_LARGE_VINCULUM    },
    { "apostrophus", (int64_t)D_NTS_LA_LARGE_APOSTROPHUS },
    { "repeat",      (int64_t)D_NTS_LA_LARGE_REPEAT      },
    { "refuse",      (int64_t)D_NTS_LA_LARGE_REFUSE      }
};

static const struct dj_option_env_name dj_internal_fallback_names[] =
{
    { "digits", (int64_t)D_NTS_LA_LARGE_DIGITS },
    { "refuse", (int64_t)D_NTS_LA_LARGE_REFUSE }
};

static const struct dj_option_env_var dj_internal_schema_la[5] =
{
    D_INTERNAL_NTS_FLAG_ROW("commas",
                            D_CFG_NTS_LA_FLAGS,
                            1,
                            "commas between thousand-segments"),
    D_INTERNAL_NTS_FLAG_ROW("and",
                            D_CFG_NTS_LA_FLAGS,
                            2,
                            "et in two-part compounds: viginti et unus"),
    D_OPTION_ENV_CHOICE_KNOB(
        "large",
        dj_internal_large_names,
        D_CFG_NTS_LA_LARGE,
        "an abbreviation past 3999: digits, vinculum, "
        "apostrophus, repeat or refuse"),
    D_OPTION_ENV_CHOICE_KNOB("large_fallback",
                             dj_internal_fallback_names,
                             D_CFG_NTS_LA_LARGE_FALLBACK,
                             "past a numeral form's reach: digits or refuse"),
    D_OPTION_ENV_INT_RANGE_KNOB("m_limit",
                                D_CFG_NTS_LA_M_LIMIT,
                                4,
                                700,
                                "the most Ms repeat writes, 4 to 700")
};


//==============================================================================
// 2.  THE DJINS
//==============================================================================

// dj_internal_nts_storage_N
//   structs: a djin's storage, for N variables.
D_OPTION_ENV_DECLARE(dj_internal_nts_storage_1,
                     D_INTERNAL_NTS_BINDINGS,
                     1u,
                     D_INTERNAL_NTS_TEXT);
D_OPTION_ENV_DECLARE(dj_internal_nts_storage_2,
                     D_INTERNAL_NTS_BINDINGS,
                     2u,
                     D_INTERNAL_NTS_TEXT);
D_OPTION_ENV_DECLARE(dj_internal_nts_storage_3,
                     D_INTERNAL_NTS_BINDINGS,
                     3u,
                     D_INTERNAL_NTS_TEXT);
D_OPTION_ENV_DECLARE(dj_internal_nts_storage_5,
                     D_INTERNAL_NTS_BINDINGS,
                     5u,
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

static struct dj_internal_nts_djin_3 dj_internal_nts_en =
{
    .frame   = D_INTERNAL_NTS_FRAME(dj_internal_nts_en,
                                    "nts_en",
                                    3u),
    .storage = { .var_block = { &dj_internal_schema_en[0],
                                &dj_internal_schema_en[1],
                                &dj_internal_schema_en[2] } }
};

static struct dj_internal_nts_djin_1 dj_internal_nts_es =
{
    .frame   = D_INTERNAL_NTS_FRAME(dj_internal_nts_es,
                                    "nts_es",
                                    1u),
    .storage = { .var_block = { &dj_internal_schema_es[0] } }
};

static struct dj_internal_nts_djin_2 dj_internal_nts_fr =
{
    .frame   = D_INTERNAL_NTS_FRAME(dj_internal_nts_fr,
                                    "nts_fr",
                                    2u),
    .storage = { .var_block = { &dj_internal_schema_fr[0],
                                &dj_internal_schema_fr[1] } }
};

static struct dj_internal_nts_djin_1 dj_internal_nts_it =
{
    .frame   = D_INTERNAL_NTS_FRAME(dj_internal_nts_it,
                                    "nts_it",
                                    1u),
    .storage = { .var_block = { &dj_internal_schema_it[0] } }
};

static struct dj_internal_nts_djin_1 dj_internal_nts_pt =
{
    .frame   = D_INTERNAL_NTS_FRAME(dj_internal_nts_pt,
                                    "nts_pt",
                                    1u),
    .storage = { .var_block = { &dj_internal_schema_pt[0] } }
};

static struct dj_internal_nts_djin_5 dj_internal_nts_la =
{
    .frame   = D_INTERNAL_NTS_FRAME(dj_internal_nts_la,
                                    "nts_la",
                                    5u),
    .storage = { .var_block = { &dj_internal_schema_la[0],
                                &dj_internal_schema_la[1],
                                &dj_internal_schema_la[2],
                                &dj_internal_schema_la[3],
                                &dj_internal_schema_la[4] } }
};


//==============================================================================
// 3.  THE CALLS
//==============================================================================

/*
d_nts_djin
  A switch over the six static frames, so an id out of range is NULL rather
than an index past a table.
*/
struct dj_option_env*
d_nts_djin(
    int _id
)
{
    switch (_id)
    {
        case D_NTS_DJIN_EN: return &dj_internal_nts_en.frame;
        case D_NTS_DJIN_ES: return &dj_internal_nts_es.frame;
        case D_NTS_DJIN_FR: return &dj_internal_nts_fr.frame;
        case D_NTS_DJIN_IT: return &dj_internal_nts_it.frame;
        case D_NTS_DJIN_PT: return &dj_internal_nts_pt.frame;
        case D_NTS_DJIN_LA: return &dj_internal_nts_la.frame;
        default:            return NULL;
    }
}

/*
d_nts_register
  Adds the djins in id order and stops at the first failure, so a registry
that refuses one keeps those before it and never sees those after.
*/
struct dj_option_result
d_nts_register(
    struct dj_option_env_registry* _registry
)
{
    struct dj_option_env_registry* const registry =
        (_registry != NULL) ? _registry : d_option_env_registry();
    struct dj_option_result result =
        d_option_fail(D_OPTION_STATUS_INVALID_ARGUMENT);

    for (int id = 0; id < (int)D_NTS_DJINS; ++id)
    {
        result = d_option_env_registry_add(registry,
                                           d_nts_djin(id));

        if (!result.is_ok)
        {
            return result;
        }
    }

    return result;
}

/**
 * @brief A djin's bool variable, read globally.
 *
 * @param[in] _id   the djin's dj_nts_djin_id.
 * @param[in] _var  the variable's index in the djin's schema.
 * @return 1 if it is true, else 0.
 */
static
unsigned
d_internal_nts_bool(
    int      _id,
    uint32_t _var
)
{
    const struct dj_option_env* const frame = d_nts_djin(_id);

    return d_option_env_bool(frame,
                             D_OPTION_ENV_GLOBAL,
                             D_OPTION_ENV_ID(frame->depth,
                                             _var)) ? 1u : 0u;
}

/**
 * @brief A djin's choice or int variable, read globally.
 *
 * @param[in] _id   the djin's dj_nts_djin_id.
 * @param[in] _var  the variable's index in the djin's schema.
 * @return its value.
 */
static
int64_t
d_internal_nts_int(
    int      _id,
    uint32_t _var
)
{
    const struct dj_option_env* const frame = d_nts_djin(_id);

    return d_option_env_int(frame,
                            D_OPTION_ENV_GLOBAL,
                            D_OPTION_ENV_ID(frame->depth,
                                            _var));
}

/*
d_nts_apply
  Each flag variable becomes its module's bit by multiplying the bool, 0 or
1, by the bit, so no branch is needed. Latin's forms go through
d_nts_la_set_program_large, which checks them once more: a value its djin
accepted is always in range, so the call cannot refuse.
*/
void
d_nts_apply(void)
{
    d_nts_set_program_flags(
        (d_internal_nts_bool(D_NTS_DJIN_EN,
                             0u) * (unsigned)D_NTS_FLAG_HYPHENS) |
        (d_internal_nts_bool(D_NTS_DJIN_EN,
                             1u) * (unsigned)D_NTS_FLAG_COMMAS) |
        (d_internal_nts_bool(D_NTS_DJIN_EN,
                             2u) * (unsigned)D_NTS_FLAG_AND));
    d_nts_es_set_program_flags(d_internal_nts_bool(D_NTS_DJIN_ES,
                                                   0u) *
                               (unsigned)D_NTS_ES_FLAG_GROUP_DOTS);
    d_nts_fr_set_program_flags(
        (d_internal_nts_bool(D_NTS_DJIN_FR,
                             0u) *
         (unsigned)D_NTS_FR_FLAG_HYPHENS) |
        (d_internal_nts_bool(D_NTS_DJIN_FR,
                             1u) *
         (unsigned)D_NTS_FR_FLAG_COMMAS));
    d_nts_it_set_program_flags(d_internal_nts_bool(D_NTS_DJIN_IT,
                                                   0u) *
                               (unsigned)D_NTS_IT_FLAG_GROUP_DOTS);
    d_nts_pt_set_program_flags(d_internal_nts_bool(D_NTS_DJIN_PT,
                                                   0u) *
                               (unsigned)D_NTS_PT_FLAG_GROUP_DOTS);
    d_nts_la_set_program_flags(
        (d_internal_nts_bool(D_NTS_DJIN_LA,
                             0u) *
         (unsigned)D_NTS_LA_FLAG_COMMAS) |
        (d_internal_nts_bool(D_NTS_DJIN_LA,
                             1u) * (unsigned)D_NTS_LA_FLAG_ET));

    struct dj_nts_la_large large = { 0 };
    large.form                   = (int)d_internal_nts_int(D_NTS_DJIN_LA,
                                                           2u);
    large.fallback               = (int)d_internal_nts_int(D_NTS_DJIN_LA,
                                                           3u);
    large.m_limit                = (unsigned)d_internal_nts_int(D_NTS_DJIN_LA,
                                                                4u);
    (void)d_nts_la_set_program_large(&large);

    return;
}


#endif  // RE_STD_HAS_INT64
