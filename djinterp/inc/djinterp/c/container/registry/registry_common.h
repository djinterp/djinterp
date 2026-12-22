/*******************************************************************************
* djinterp [container]                                         registry_common.h
*
*   Shared types/utilities for:
*     1) in-memory djinterp cvar registry (Source-style cvars)
*     2) Windows Registry wrapper/sync helpers
*
*   NOTE: The cvar registry struct is `dj_cvar_registry` to avoid collision
*   with the general-purpose `dj_registry` in registry.h.  Both headers may
*   be included in the same translation unit.
*
* HOW TO USE
* ----------
*   Included by registry.h rather than by callers: the types and comparisons the
* registry and its users share, d_registry_strcmp among them.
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
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/container/registry/registry_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.12.16
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FLAGS
    -----
    1.  D_CVAR_REGISTRY_FLAG_NONE
    2.  D_CVAR_REGISTRY_FLAG_CASE_SENSITIVE
    3.  D_CVAR_REGISTRY_FLAG_OWNS_VALUES
    4.  D_REGISTRY_VALUE_FLAG_NONE
    5.  D_REGISTRY_VALUE_FLAG_HAS_VALUE
    6.  D_REGISTRY_VALUE_FLAG_OWNED
    7.  D_REGISTRY_VALUE_FLAG_INITIALIZED
2.  SCHEMA AND VALUES
    -----------------
    1.  dj_registry_schema_row
    2.  dj_registry_value
    3.  dj_cvar_registry
3.  CONVENIENCE SCHEMA INITIALIZER
    ------------------------------
    1.  D_REGISTRY_SCHEMA_ROW
4.  SHARED FUNCTION DECLARATIONS (IMPLEMENTED IN REGISTRY_COMMON.C)
    ---------------------------------------------------------------
    1.  d_registry_strcmp
    2.  d_registry_schema_max_enum_key
*/

#ifndef DJINTERP_C_CONTAINER_REGISTRY_COMMON_H
#define DJINTERP_C_CONTAINER_REGISTRY_COMMON_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"        // framework root
#include "../../meta/type_info.h"  // dj_type_info64
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint16_t, uint32_t


D_EXTERN_C_BEGIN

// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if RE_STD_HAS_INT64


//==============================================================================
// 1.  FLAGS
//==============================================================================

// 1.1
// D_CVAR_REGISTRY_FLAG_NONE
//   constant: the `flags` member of `dj_cvar_registry` with no bit set. Its
// bits describe the registry as a whole: how keys are matched, and whether the
// registry frees the values it holds.
#define D_CVAR_REGISTRY_FLAG_NONE              0x00000000u

// 1.2
// D_CVAR_REGISTRY_FLAG_CASE_SENSITIVE
//   constant: a `dj_cvar_registry` flag bit: keys match only when their case
// matches too.
#define D_CVAR_REGISTRY_FLAG_CASE_SENSITIVE    0x00000001u

// 1.3
// D_CVAR_REGISTRY_FLAG_OWNS_VALUES
//   constant: a `dj_cvar_registry` flag bit: the registry frees the values it
// holds.
#define D_CVAR_REGISTRY_FLAG_OWNS_VALUES       0x00000002u

// 1.4
// D_REGISTRY_VALUE_FLAG_NONE
//   constant: the `flags` member of `dj_registry_value` with no bit set. Its
// bits describe one slot: whether it holds a value, whether that value's memory
// belongs to the registry, and whether the schema has assigned it a type and
// default.
#define D_REGISTRY_VALUE_FLAG_NONE             0x00000000u

// 1.5
// D_REGISTRY_VALUE_FLAG_HAS_VALUE
//   constant: a `dj_registry_value` flag bit: the slot currently holds a value.
#define D_REGISTRY_VALUE_FLAG_HAS_VALUE        0x00000001u

// 1.6
// D_REGISTRY_VALUE_FLAG_OWNED
//   constant: a `dj_registry_value` flag bit: the value's memory belongs to the
// registry.
#define D_REGISTRY_VALUE_FLAG_OWNED            0x00000002u

// 1.7
// D_REGISTRY_VALUE_FLAG_INITIALIZED
//   constant: a `dj_registry_value` flag bit: the schema has assigned the slot
// a type and default.
#define D_REGISTRY_VALUE_FLAG_INITIALIZED      0x00000004u


//==============================================================================
// 2.  SCHEMA AND VALUES
//==============================================================================
//   schema rows can have duplicates (aliases), but they must share a single
// value slot via enum_key; values are stored densely by enum_key (0..max_enum).

// 2.1
// dj_registry_schema_row
//   type: immutable lookup row (may be duplicated for aliases).
struct dj_registry_schema_row
{
    const char*    key;            // canonical key (or alias)
    const char*    abbreviation;   // optional short key (or alias), may be NULL
    uint16_t       enum_key;       // dense enum index (preferred)
    dj_type_info64 type;           // D_TYPE_INFO_*
    const void*    default_value;  // pointer default, or address of a scalar
    const char*    description;    // optional help text
};

// 2.2
// dj_registry_value
//   type: mutable value slot keyed by enum_key.
//   notes:
//     - default_value is kept const
//     - the current value may be owned by the registry (the OWNED flag), in
//       which case free_fn releases it.
struct dj_registry_value
{
    dj_type_info64 type;
    const void*    default_value;

    void*          value;          // current value (pointer or boxed bytes)
    fn_free        free_fn;        // optional destructor for owned values
    uint32_t       flags;
};

// 2.3
// dj_cvar_registry
//   type: schema + dense values map for typed console variables.
//   notes:
//     - Renamed from `dj_registry` to avoid collision with the general-purpose
//       dj_registry defined in registry.h.
struct dj_cvar_registry
{
    const struct dj_registry_schema_row* schema;
    size_t                               schema_count;

    struct dj_registry_value*            values;        // indexed by enum_key
    size_t                               values_count;  // usually max_enum + 1

    uint32_t                             flags;
};


//==============================================================================
// 3.  CONVENIENCE SCHEMA INITIALIZER
//==============================================================================

// 3.1
// D_REGISTRY_SCHEMA_ROW
//   macro: brace initializer for one `dj_registry_schema_row`. Casts each field
// to its declared type so a schema table can be written as a list of rows
// without a cast at every entry. Alias rows repeat `_enum_key` to share a
// single value slot.
#define D_REGISTRY_SCHEMA_ROW(_key, _abbr, _enum_key, _type, _default, _desc)  \
    {                                                                          \
        (_key),                                                                \
        (_abbr),                                                               \
        (uint16_t)(_enum_key),                                                 \
        (dj_type_info64)(_type),                                               \
        (const void*)(_default),                                               \
        (_desc)                                                                \
    }


//==============================================================================
// 4.  SHARED FUNCTION DECLARATIONS (IMPLEMENTED IN REGISTRY_COMMON.C)
//==============================================================================

// 4.1
/**
 * @brief Strcmp with optional ASCII case-insensitivity. notes: - NULL handling:
 *        * both NULL => 0 * NULL < non-NULL.
 *
 * @param[in] _a               the first key; may be NULL.
 * @param[in] _b               the second key; may be NULL.
 * @param[in] _case_sensitive  whether the comparison respects case.
 * @return An integer less than, equal to, or greater than zero as `_a` sorts
 *         before, with, or after `_b`. A NULL key sorts before any non-NULL
 *         one.
 */
int
d_registry_strcmp(
    const char* _a,
    const char* _b,
    bool        _case_sensitive
);

// 4.2
/**
 * @brief Finds maximum enum_key in schema rows. return: max enum_key; returns 0
 *        if schema is NULL or schema_count is 0.
 *
 * @param[in] _schema        the schema rows to scan; may be NULL.
 * @param[in] _schema_count  the number of rows at `_schema`.
 * @return The largest `enum_key` in the schema, or 0 when the schema is empty
 *         or NULL. The dense value array must hold this many slots plus one.
 */
uint16_t
d_registry_schema_max_enum_key(
    const struct dj_registry_schema_row* _schema,
    size_t                               _schema_count
);

#endif  // RE_STD_HAS_INT64

D_EXTERN_C_END


#endif // DJINTERP_C_CONTAINER_REGISTRY_COMMON_H
