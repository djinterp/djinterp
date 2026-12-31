/*******************************************************************************
* djinterp [text]                                                text_template.h
*
* Marker-aware text templates, built on str_interp.h.
*   A key is written between a prefix and a suffix of the caller's choosing -
* "{{" and "}}", "%" and "%", "${" and "}" - and bound to a string, to another
* template for nested expansion, to a function for computed text, or to a list
* that repeats a sub-template over a counted sequence.
*
*   List bindings give iteration without loop syntax in the template. A key is
* bound to a sub-template, a count and a callback; rendering then loops count
* times: it clears the sub-template, binds the automatic keys _index, _number,
* _count, _is_first and _is_last, calls the callback to bind the rest, renders
* the sub-template and appends the result, with an optional separator between
* items. A callback for an outer list can bind an inner list on its
* sub-template, and every level counts against the template's depth limit.
*
*   Nothing here has a fixed limit on bindings, markers or keys: every string is
* allocated with its length, the binding array grows, and the depth limit is the
* template's own, set at run time.
*
* HOW TO USE
* ----------
*   Make a template with d_text_template_new, or
* d_text_template_new_with_markers for markers other than "%"; bind keys with
* d_text_template_bind_string, d_text_template_bind_template,
* d_text_template_bind_function and d_text_template_bind_list; render a format
* with d_text_template_render into a buffer, sized first with
* d_text_template_render_length, or with d_text_template_render_alloc into an
* allocation; free it with d_text_template_free. d_text_template_wrap_keys puts
* the markers around bare key names in a string.
*
* OPTIONS
* -------
*   Per template, its markers (d_text_template_set_markers), its nesting depth
* (d_text_template_set_max_depth) and the format it renders through inside
* another (d_text_template_set_format); per list binding, its separator and
* padding, in struct dj_text_template_list_options (text_template_options.h).
*
* CONFIGURATION
* -------------
*   What a new template starts with, in config/c/text/cfg_text_template.h:
* D_CFG_TEXT_TEMPLATE_DEPTH (16), D_CFG_TEXT_TEMPLATE_CAPACITY (8), and
* D_CFG_TEXT_TEMPLATE_PREFIX and D_CFG_TEXT_TEMPLATE_SUFFIX ("%" and "%"),
* each the D_TEXT_TEMPLATE_DEFAULT_* of its name.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/text/text_template.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.26
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DEFAULT VALUES
    --------------
2.  ENUMERATIONS
    ------------
3.  FUNCTION TYPES
    --------------
4.  STRUCTURES
    ----------
5.  TEMPLATE LIFECYCLE
    ------------------
6.  MARKER CONFIGURATION
    --------------------
7.  NESTING DEPTH CONFIGURATION
    ---------------------------
8.  BINDING MANAGEMENT
    ------------------
9.  RENDERING
    ---------
10. KEY WRAPPING UTILITY
    --------------------
11. UTILITY FUNCTIONS
    -----------------
*/

#ifndef DJINTERP_C_TEXT_TEMPLATE_H
#define DJINTERP_C_TEXT_TEMPLATE_H 1

// std
#include <stddef.h>  // size_t, NULL
// djinterp
#include "../djinterp.h"                            // framework root
#include "./str_interp.h"                           // dj_str_interp_context
#include "./text_template_options.h"                // list options
#include "../../config/c/text/cfg_text_template.h"  // D_CFG_TEXT_TEMPLATE_*


//   C linkage for everything below, so that C and C++ see one set of names.
D_EXTERN_C_BEGIN

// forward declarations
struct dj_text_template;  // the list callback names it before its definition


//==============================================================================
// 1.  DEFAULT VALUES
//==============================================================================

// D_TEXT_TEMPLATE_DEFAULT_NESTING_DEPTH
//   constant: a new template's limit on nested expansion, shared by every way
// of nesting - template, function and list bindings - where each level of a
// list's iteration that renders a sub-template counts as one: the knob
// D_CFG_TEXT_TEMPLATE_DEPTH, 16 unless set. d_text_template_set_max_depth sets
// a template's own.
#define D_TEXT_TEMPLATE_DEFAULT_NESTING_DEPTH                                 \
    D_CFG_NORM(D_CFG_TEXT_TEMPLATE_DEPTH)

// D_TEXT_TEMPLATE_DEFAULT_BINDING_CAPACITY
//   constant: the slots a new template's binding array starts with, the knob
// D_CFG_TEXT_TEMPLATE_CAPACITY, 8 unless set. The array grows past it, so it is
// a hint, not a limit.
#define D_TEXT_TEMPLATE_DEFAULT_BINDING_CAPACITY                              \
    D_CFG_NORM(D_CFG_TEXT_TEMPLATE_CAPACITY)

// D_TEXT_TEMPLATE_DEFAULT_PREFIX
//   constant: a new template's prefix marker, the knob
// D_CFG_TEXT_TEMPLATE_PREFIX, "%" unless set, until d_text_template_set_markers
// sets its own.
#define D_TEXT_TEMPLATE_DEFAULT_PREFIX D_CFG_TEXT_TEMPLATE_PREFIX

// D_TEXT_TEMPLATE_DEFAULT_SUFFIX
//   constant: a new template's suffix marker, the knob
// D_CFG_TEXT_TEMPLATE_SUFFIX, "%" unless set, until d_text_template_set_markers
// sets its own.
#define D_TEXT_TEMPLATE_DEFAULT_SUFFIX D_CFG_TEXT_TEMPLATE_SUFFIX


//==============================================================================
// 2.  ENUMERATIONS
//==============================================================================

// dj_text_template_binding_type
//   enum: the type of value a binding maps to.
enum dj_text_template_binding_type
{
    // binding maps a key to a plain string value
    D_TEXT_TEMPLATE_BINDING_STRING,

    // binding maps a key to another text template (nested)
    D_TEXT_TEMPLATE_BINDING_TEMPLATE,

    // binding maps a key to a user-supplied function that produces the
    // replacement string at render time
    D_TEXT_TEMPLATE_BINDING_FUNCTION,

    // binding maps a key to a list iteration: a sub-template is rendered
    // once per item, with per-item bindings supplied by a user callback
    D_TEXT_TEMPLATE_BINDING_LIST
};

// dj_text_template_error
//   enum: error codes returned by text template functions.
enum dj_text_template_error
{
    D_TEXT_TEMPLATE_SUCCESS = 0,
    D_TEXT_TEMPLATE_ERROR_NULL_PARAM,
    D_TEXT_TEMPLATE_ERROR_BUFFER_TOO_SMALL,
    D_TEXT_TEMPLATE_ERROR_KEY_NOT_FOUND,
    D_TEXT_TEMPLATE_ERROR_NESTING_TOO_DEEP,
    D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED,
    D_TEXT_TEMPLATE_ERROR_INVALID_MARKER,
    D_TEXT_TEMPLATE_ERROR_INTERP_FAILED,
    D_TEXT_TEMPLATE_ERROR_CYCLE_DETECTED,
    D_TEXT_TEMPLATE_ERROR_FUNCTION_FAILED,

    // the per-item callback for a list binding returned false, aborting
    // iteration; the index at which the callback failed is not captured
    // here but can be tracked by the callback's own context
    D_TEXT_TEMPLATE_ERROR_LIST_CALLBACK_FAILED,

    // the sub-template render failed during list iteration; this may be
    // caused by a missing binding in the sub-template, a nesting depth
    // overflow, or any other render-time error within the item template
    D_TEXT_TEMPLATE_ERROR_LIST_ITEM_RENDER_FAILED
};


//==============================================================================
// 3.  FUNCTION TYPES
//==============================================================================

// dj_text_template_fn
//   function pointer: a user-supplied callback invoked at render time for
// function bindings. The function receives an opaque context pointer and must
// allocate and return the replacement string through `_out_result`. The caller
// (the renderer) is responsible for freeing `*_out_result`.
//
// Parameter(s):
//   _context:    opaque user data (may be NULL)
//   _out_result: on success, set to a heap-allocated null-terminated string
//
// Return:
//   D_TEXT_TEMPLATE_SUCCESS on success, or an appropriate error code.
typedef enum dj_text_template_error (*dj_text_template_fn)(void*  _context,
                                                           char** _out_result);

// dj_text_template_list_fn
//   function pointer: a per-item callback invoked during list binding
// rendering. Called once for each item (index 0 through _count - 1).
// The callback's job is to bind domain-specific keys onto `_item_template`;
// the renderer has already cleared any prior bindings and injected the
// auto-keys (_index, _number, _count, _is_first, _is_last) before this
// callback runs.
//
// Parameter(s):
//   _index:         0-based item index within the list
//   _count:         total number of items in the list
//   _item_template: the sub-template to bind keys onto; auto-keys are
//                   already bound, all other bindings from the previous
//                   iteration have been cleared
//   _context:       opaque user data (may be NULL)
//
// Return:
//   true on success (continue iteration), false to abort (the renderer
//   will return D_TEXT_TEMPLATE_ERROR_LIST_CALLBACK_FAILED).
//
// Note:
//   The callback must not free or reallocate `_item_template`. The callback
//   may bind string, template, function, or list bindings (for nested
//   iteration) onto `_item_template`. Bound values must remain valid until
//   the callback returns - the renderer will render the sub-template
//   immediately after the callback.
typedef bool (*dj_text_template_list_fn)(
                 size_t                   _index,
                 size_t                   _count,
                 struct dj_text_template* _item_template,
                 void*                    _context);


//==============================================================================
// 4.  STRUCTURES
//==============================================================================

// dj_text_template_marker_config
//   struct: configuration for the prefix and suffix marker strings used to
// delimit specifier keys within a template string.
//
//   Both prefix and suffix are heap-allocated sized strings. Ownership is
// held by the template struct; they are freed when the template is freed
// or when new markers are set. Implemented using d_strdup / d_strndup
// from string_fn.h.
struct dj_text_template_marker_config
{
    // prefix string placed before a key (e.g., "%", "{{", "${")
    // heap-allocated; NULL only before initialization
    char*  prefix;

    // length of the prefix string (excluding null terminator)
    size_t prefix_length;

    // suffix string placed after a key (e.g., "%", "}}", "}")
    // heap-allocated; NULL only before initialization
    char*  suffix;

    // length of the suffix string (excluding null terminator)
    size_t suffix_length;
};

// dj_text_template_binding
//   struct: a single binding that associates a key name with a string value,
// a nested text template, a user-supplied function, or a list iteration.
//
//   The key is a heap-allocated sized string (using d_strdup from
// string_fn.h). String values are also heap-allocated sized strings.
struct dj_text_template_binding
{
    // the key name for this binding (heap-allocated via d_strdup)
    char*  key;

    // length of the key string (excluding null terminator)
    size_t key_length;

    // type of this binding (string, template, function, or list)
    enum dj_text_template_binding_type type;

    // the bound value (interpreted according to `type`)
    union
    {
        // for D_TEXT_TEMPLATE_BINDING_STRING:
        //   heap-allocated sized string (via d_strndup from string_fn.h)
        struct
        {
            char*  text;
            size_t length;
        } string;

        // for D_TEXT_TEMPLATE_BINDING_TEMPLATE:
        //   pointer to another template (not owned; caller manages lifetime)
        struct dj_text_template* tmpl;

        // for D_TEXT_TEMPLATE_BINDING_FUNCTION:
        //   callback + context (context not owned; caller manages lifetime)
        struct
        {
            dj_text_template_fn fn;
            void*               context;
        } function;

        // for D_TEXT_TEMPLATE_BINDING_LIST:
        //   sub-template, count, per-item callback, context, and options
        //   (sub-template and context not owned; caller manages lifetimes)
        struct
        {
            // the item template rendered once per iteration; not owned
            // by the binding - caller must keep it alive until after
            // the parent template is rendered
            struct dj_text_template* item_template;

            // number of items to iterate; the callback is invoked
            // exactly this many times (0 through count - 1)
            size_t                  count;

            // per-item callback that binds domain-specific keys onto
            // item_template before each render pass
            dj_text_template_list_fn bind_fn;

            // opaque context pointer passed to bind_fn on each call;
            // not owned by the binding
            void*                   context;

            // rendering options: separator, empty text, number padding;
            // these are copied from the options struct at bind time, so
            // the caller's options struct need not outlive the bind call
            struct dj_text_template_list_options options;
        } list;
    } value;
};

// dj_text_template
//   struct: a text template with marker configuration and a dynamically-
// allocated array of bindings that map keys to string values, nested
// templates, user-supplied functions, or list iterations. Uses a
// dj_str_interp_context internally for the actual substitution pass.
//
//   The binding array grows automatically via d_memcpy / d_memdup_s from
// dmemory.h when capacity is exceeded. Key lookups use d_strequals from
// string_fn.h for length-aware comparison.
struct dj_text_template
{
    // marker configuration (prefix/suffix sized strings, heap-allocated)
    struct dj_text_template_marker_config marker;

    // dynamically-allocated array of bindings (heap-allocated via
    // dmemory.h; grown by doubling when binding_count reaches
    // binding_capacity)
    struct dj_text_template_binding* bindings;

    // number of currently registered bindings
    size_t                          binding_count;

    // allocated capacity of the bindings array (in number of slots);
    // starts at D_TEXT_TEMPLATE_DEFAULT_BINDING_CAPACITY and grows
    // automatically
    size_t                          binding_capacity;

    // maximum recursion depth for nested expansion; applies to all
    // nesting mechanisms (nested templates, function bindings, list
    // bindings); defaults to D_TEXT_TEMPLATE_DEFAULT_NESTING_DEPTH;
    // configurable via d_text_template_set_max_depth()
    size_t                          max_nesting_depth;

    // the format another template that holds this one renders it through,
    // as a nested template or a list's item (heap-allocated); NULL until
    // d_text_template_set_format sets it
    char*                           format;
};


//==============================================================================
// 5.  TEMPLATE LIFECYCLE
//==============================================================================

/**
 * @brief Allocate and initialize a new template with default markers ("%"/"%"
 *        from D_TEXT_TEMPLATE_DEFAULT_PREFIX/SUFFIX), an empty binding array of
 *        D_TEXT_TEMPLATE_DEFAULT_BINDING_CAPACITY slots, and max nesting depth
 *        of D_TEXT_TEMPLATE_DEFAULT_NESTING_DEPTH.
 *
 * @return a non-NULL pointer on success, or NULL on allocation failure.
 */
struct dj_text_template*
d_text_template_new(void);

/**
 * @brief Allocate and initialize a new template with the specified prefix and
 *        suffix marker strings. Both are duplicated via d_strdup from
 *        string_fn.h.
 *
 * @param[in] _prefix  prefix marker string (null-terminated); must not be NULL.
 * @param[in] _suffix  suffix marker string (null-terminated); must not be NULL.
 * @return a non-NULL pointer on success, or NULL on allocation failure or NULL
 *         params.
 */
struct dj_text_template*
d_text_template_new_with_markers(
    const char* _prefix,
    const char* _suffix
);

/**
 * @brief Free a template and all owned resources. Frees the marker strings, all
 *        binding keys and string values (via string_fn.h), and the binding
 *        array itself (via dmemory.h). Does not free referenced templates,
 *        function contexts, or list item templates (these are not owned).
 *        NULL-safe.
 *
 * @param[in,out] _template  the template to free; may be NULL.
 */
void
d_text_template_free(
    struct dj_text_template* _template
);

/**
 * @brief Remove all bindings from a template without freeing the template
 *        itself. Frees all binding keys and string values. Resets binding_count
 *        to 0 but retains the allocated binding_capacity. Does not modify
 *        markers or max_nesting_depth. NULL-safe.
 *
 * @param[in,out] _template  the template to clear; may be NULL.
 */
void
d_text_template_clear(
    struct dj_text_template* _template
);


//==============================================================================
// 6.  MARKER CONFIGURATION
//==============================================================================

/**
 * @brief Sets the prefix and suffix marker strings for a template. Frees the
 *        old marker strings and duplicates the new ones via d_strdup from
 *        string_fn.h. Empty strings are not allowed.
 *
 * @param[in,out] _template  the template to configure.
 * @param[in]     _prefix    the prefix marker string.
 * @param[in]     _suffix    the suffix marker string.
 * @return D_TEXT_TEMPLATE_SUCCESS on success, or an appropriate error code.
 */
enum dj_text_template_error
d_text_template_set_markers(
    struct dj_text_template* _template,
    const char*              _prefix,
    const char*              _suffix
);

/**
 * @brief Returns the prefix marker string.
 *
 * @param[in] _template  the template to query.
 * @return the prefix string, or NULL if _template is NULL.
 */
const char*
d_text_template_get_prefix(
    const struct dj_text_template* _template
);

/**
 * @brief Returns the suffix marker string.
 *
 * @param[in] _template  the template to query.
 * @return the suffix string, or NULL if _template is NULL.
 */
const char*
d_text_template_get_suffix(
    const struct dj_text_template* _template
);


//==============================================================================
// 7.  NESTING DEPTH CONFIGURATION
//==============================================================================

/**
 * @brief Sets the maximum recursion depth for nested template expansion. This
 *        limit applies to all nesting mechanisms: nested template bindings,
 *        function bindings, and list bindings.
 *
 * @param[in,out] _template  the template to configure.
 * @param[in]     _depth     the new maximum nesting depth.
 * @return D_TEXT_TEMPLATE_SUCCESS on success, or
 *         D_TEXT_TEMPLATE_ERROR_NULL_PARAM if _template is NULL.
 */
enum dj_text_template_error
d_text_template_set_max_depth(
    struct dj_text_template* _template,
    size_t                   _depth
);

/**
 * @brief Returns the maximum recursion depth configured for this template.
 *
 * @param[in] _template  the template to query.
 * @return the max nesting depth, or 0 if _template is NULL.
 */
size_t
d_text_template_get_max_depth(
    const struct dj_text_template* _template
);

/**
 * @brief Sets the format a template is rendered through where another template
 *        holds it: as a nested template, or as a list's item. The format is
 *        copied, and d_text_template_clear leaves it. d_text_template_render
 *        and its kin take their own format, and do not read this one.
 *
 * @note A nested template with no format renders as nothing; a list's item
 *       with none renders as each of its keys' values, in the order bound.
 *
 * @param[in,out] _template  the template to configure.
 * @param[in]     _format    the format; NULL for none.
 * @return D_TEXT_TEMPLATE_SUCCESS; D_TEXT_TEMPLATE_ERROR_NULL_PARAM if
 *         _template is NULL; or D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED, the
 *         format as it was.
 */
enum dj_text_template_error
d_text_template_set_format(
    struct dj_text_template* _template,
    const char*              _format
);

/**
 * @brief Returns the format a template is rendered through inside another.
 *
 * @param[in] _template  the template to query.
 * @return the template's own copy, or NULL if it has none or _template is NULL.
 */
const char*
d_text_template_get_format(
    const struct dj_text_template* _template
);


//==============================================================================
// 8.  BINDING MANAGEMENT
//==============================================================================

/**
 * @brief Bind a key to a string value. Both key and value are duplicated via
 *        d_strdup / d_strndup from string_fn.h. If a binding with the same key
 *        already exists (compared via d_strequals), it is replaced. The binding
 *        array grows automatically via dmemory.h if capacity is exceeded.
 *
 * @param[in,out] _template  the template to add the binding to.
 * @param[in]     _key       the key name (null-terminated).
 * @param[in]     _value     the string value to bind (null-terminated).
 * @return D_TEXT_TEMPLATE_SUCCESS : binding added or updated.
 *         D_TEXT_TEMPLATE_ERROR_NULL_PARAM : _template, _key, or _value is
 *         NULL. D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED : string duplication or
 *         array growth failed.
 */
enum dj_text_template_error
d_text_template_bind_string(
    struct dj_text_template* _template,
    const char*              _key,
    const char*              _value
);

/**
 * @brief Bind a key to a string value with explicit lengths. Uses d_strndup
 *        from string_fn.h for length-aware duplication, avoiding strlen calls
 *        when lengths are already known.
 *
 * @param[in,out] _template      the template to add the binding to.
 * @param[in]     _key           the key name.
 * @param[in]     _key_length    the length of the key string.
 * @param[in]     _value         the string value to bind.
 * @param[in]     _value_length  the length of the value string.
 * @return D_TEXT_TEMPLATE_SUCCESS on success, or an appropriate error code.
 */
enum dj_text_template_error
d_text_template_bind_string_n(
    struct dj_text_template* _template,
    const char*              _key,
    size_t                   _key_length,
    const char*              _value,
    size_t                   _value_length
);

/**
 * @brief Binds a key to another text template for nested expansion: the key is
 *        replaced by the nested template's own format rendered with its own
 *        bindings (d_text_template_set_format). The nested template is
 *        referenced but not owned by this binding; the caller must ensure it
 *        remains valid for the lifetime of this binding.
 *
 * @param[in,out] _template  the template to add the binding to.
 * @param[in]     _key       the key name (null-terminated).
 * @param[in,out] _nested    pointer to the nested template.
 * @return D_TEXT_TEMPLATE_SUCCESS on success, or an appropriate error code.
 */
enum dj_text_template_error
d_text_template_bind_template(
    struct dj_text_template* _template,
    const char*              _key,
    struct dj_text_template* _nested
);

/**
 * @brief Binds a key to a user-supplied function that produces the replacement
 *        string at render time. The function callback and context are stored in
 *        the binding but not owned; the caller manages their lifetimes.
 *
 * @param[in,out] _template  the template to add the binding to.
 * @param[in]     _key       the key name (null-terminated).
 * @param[in]     _fn        the callback invoked at render time; must not be
 *                           NULL.
 * @param[in]     _context   opaque user data passed to _fn (may be NULL).
 * @return D_TEXT_TEMPLATE_SUCCESS on success, or an appropriate error code.
 */
enum dj_text_template_error
d_text_template_bind_function(
    struct dj_text_template* _template,
    const char*              _key,
    dj_text_template_fn      _fn,
    void*                    _context
);

/**
 * @brief Bind a key to a list iteration. When the renderer encounters this key
 *        during expansion, it iterates `_count` times, rendering the
 *        sub-template `_item_template` once per item.
 *
 * @param[in,out] _template       the parent template to add the binding to.
 * @param[in]     _key            the key name (null-terminated) that triggers
 *                                iteration.
 * @param[in,out] _item_template  sub-template rendered per item, through the
 *                                format d_text_template_set_format gave it.
 * @param[in]     _count          number of items (iterations); may be 0.
 * @param[in]     _bind_fn        per-item callback; must not be NULL.
 * @param[in]     _context        opaque user data for _bind_fn (may be NULL).
 * @param[in]     _options        rendering options (separator, padding, etc.);
 *                                NULL for defaults (no separator, 1-based
 *                                zero-padded number).
 * @return D_TEXT_TEMPLATE_SUCCESS : binding added successfully.
 *         D_TEXT_TEMPLATE_ERROR_NULL_PARAM : _template, _key, _item_template,
 *         or _bind_fn is NULL. D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED : key
 *         duplication or array growth failed.
 */
enum dj_text_template_error
d_text_template_bind_list(
    struct dj_text_template*                    _template,
    const char*                                 _key,
    struct dj_text_template*                    _item_template,
    size_t                                      _count,
    dj_text_template_list_fn                    _bind_fn,
    void*                                       _context,
    const struct dj_text_template_list_options* _options
);

/**
 * @brief Removes a binding from the template by key name.
 *
 * @param[in,out] _template  the template to remove the binding from.
 * @param[in]     _key       the key name of the binding to remove.
 * @return D_TEXT_TEMPLATE_SUCCESS on success, or an appropriate error code.
 */
enum dj_text_template_error
d_text_template_unbind(
    struct dj_text_template* _template,
    const char*              _key
);

/**
 * @brief Updates the string value of an existing binding.
 *
 * @param[in,out] _template  the template containing the binding.
 * @param[in]     _key       the key name of the binding to update.
 * @param[in]     _value     the new string value.
 * @return D_TEXT_TEMPLATE_SUCCESS on success, or an appropriate error code.
 */
enum dj_text_template_error
d_text_template_update_string(
    struct dj_text_template* _template,
    const char*              _key,
    const char*              _value
);

/**
 * @brief Checks if a binding exists in the template.
 *
 * @param[in] _template  the template to search.
 * @param[in] _key       the key name to find.
 * @return true if the binding exists, false otherwise.
 */
bool
d_text_template_has_binding(
    const struct dj_text_template* _template,
    const char*                    _key
);

/**
 * @brief Return the number of currently registered bindings. Returns 0 if
 *        _template is NULL.
 *
 * @param[in] _template  the template to query.
 * @return the number of bindings, or 0 if _template is NULL.
 */
size_t
d_text_template_binding_count(
    const struct dj_text_template* _template
);


//==============================================================================
// 9.  RENDERING
//==============================================================================

/**
 * @brief Renders a template by replacing all marker-delimited keys in the
 *        format string with their bound values. Nested template bindings are
 *        recursively expanded.
 *
 * @param[in]  _template     the template containing bindings and marker config.
 * @param[in]  _format       the format string (e.g., "Hello %name%, you are
 *                           %age%.").
 * @param[out] _buffer       destination buffer for the rendered string.
 * @param[in]  _buffer_size  size of the destination buffer in bytes.
 * @return D_TEXT_TEMPLATE_SUCCESS on success, or an appropriate error code.
 */
enum dj_text_template_error
d_text_template_render(
    const struct dj_text_template* _template,
    const char*                    _format,
    char*                          _buffer,
    size_t                         _buffer_size
);

/**
 * @brief Renders a template and allocates memory for the result.
 *
 * @param[in]  _template  the template containing bindings and marker config.
 * @param[in]  _format    the format string.
 * @param[out] _result    pointer to receive the allocated result string. Caller
 *                        must free the returned string.
 * @return D_TEXT_TEMPLATE_SUCCESS on success, or an appropriate error code.
 */
enum dj_text_template_error
d_text_template_render_alloc(
    const struct dj_text_template* _template,
    const char*                    _format,
    char**                         _result
);

/**
 * @brief Calculates the length of the rendered string without performing the
 *        substitution.
 *
 * @param[in]  _template  the template containing bindings and marker config.
 * @param[in]  _format    the format string.
 * @param[out] _length    pointer to receive the calculated length (excluding
 *                        null).
 * @return D_TEXT_TEMPLATE_SUCCESS on success, or an appropriate error code.
 */
enum dj_text_template_error
d_text_template_render_length(
    const struct dj_text_template* _template,
    const char*                    _format,
    size_t*                        _length
);


//==============================================================================
// 10.  KEY WRAPPING UTILITY
//==============================================================================

/**
 * @brief Scans the input string for occurrences of any bound key name (without
 *        markers) and wraps each match with the template's prefix and suffix
 *        markers. This is useful for converting a plain string into a format
 *        string suitable for rendering.
 *
 * @param[in]  _template     the template whose keys and markers to use.
 * @param[in]  _input        the input string containing bare key names.
 * @param[out] _buffer       destination buffer for the result.
 * @param[in]  _buffer_size  size of the destination buffer in bytes.
 * @return D_TEXT_TEMPLATE_SUCCESS on success, or an appropriate error code.
 */
enum dj_text_template_error
d_text_template_wrap_keys(
    const struct dj_text_template* _template,
    const char*                    _input,
    char*                          _buffer,
    size_t                         _buffer_size
);

/**
 * @brief Like d_text_template_wrap_keys, but allocates the result buffer.
 *
 * @param[in]  _template  the template whose keys and markers to use.
 * @param[in]  _input     the input string containing bare key names.
 * @param[out] _result    pointer to receive the allocated result string. Caller
 *                        must free the returned string.
 * @return D_TEXT_TEMPLATE_SUCCESS on success, or an appropriate error code.
 */
enum dj_text_template_error
d_text_template_wrap_keys_alloc(
    const struct dj_text_template* _template,
    const char*                    _input,
    char**                         _result
);


//==============================================================================
// 11.  UTILITY FUNCTIONS
//==============================================================================

/**
 * @brief Returns a human-readable string describing the given error code.
 *
 * @param[in] _error  the error code to describe.
 * @return a constant string describing the error.
 */
const char*
d_text_template_error_string(
    enum dj_text_template_error _error
);

D_EXTERN_C_END


#endif  // DJINTERP_C_TEXT_TEMPLATE_H
