/*******************************************************************************
* djinterp [text]                                                text_template.c
*
* The marker-aware template engine.
*   Every function text_template.h declares is defined here. A render builds a
* str_interp context from the bindings - each key wrapped in the markers, each
* nested, function or list binding rendered to its text first - and lets
* d_str_interp do the substitution.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/text/text_template.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.26
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "../../../../inc/djinterp/c/text/text_template.h"  // corresponding header
// std
#include <stddef.h>  // NULL
#include <stdlib.h>  // malloc
#include <string.h>  // strlen
// djinterp
#include "../../../../inc/djinterp/c/dckdint.h"         // d_ckd_mul, d_ckd_add: sizes
#include "../../../../inc/djinterp/c/text/str_interp.h"  // dj_str_interp_context
#include "../../../../inc/djinterp/c/memory/dmemory.h"  // d_memset
#include "../../../../inc/djinterp/c/string_fn.h"       // d_strdup
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // SIZE_MAX


// the markers' knobs, D_CFG_TEXT_TEMPLATE_PREFIX and _SUFFIX: each a string
// literal of at least one character, as d_text_template_set_markers requires
D_STATIC_ASSERT(sizeof(D_TEXT_TEMPLATE_DEFAULT_PREFIX) > 1,
                "D_CFG_TEXT_TEMPLATE_PREFIX must not be empty");
D_STATIC_ASSERT(sizeof(D_TEXT_TEMPLATE_DEFAULT_SUFFIX) > 1,
                "D_CFG_TEXT_TEMPLATE_SUFFIX must not be empty");


//==============================================================================
// 1.  FORWARD DECLARATIONS FOR INTERNAL HELPERS
//==============================================================================

// forward declarations
/**
 * @brief Internal function to free the resources owned by a single binding.
 *        Frees the key string and, for string bindings, the value string. For
 *        list bindings, frees the copied separator and empty_text strings from
 *        the options. Template pointers, function contexts, and list item
 *        templates are not owned and are not freed. The binding is left with
 *        no key and an empty string value.
 *
 * @param[in,out] _binding  the binding to free resources for.
 */
static
void
d_internal_template_free_binding(
    struct dj_text_template_binding* _binding
);

/**
 * @brief Internal function to free the resources a binding's value owns: a
 *        string binding's text, and a list binding's copied separator and
 *        empty_text. The value is left an empty string, so the binding can be
 *        freed or filled again; its key is left alone.
 *
 * @param[in,out] _binding  the binding whose value to free.
 */
static
void
d_internal_template_free_value(
    struct dj_text_template_binding* _binding
);

/**
 * @brief Internal function to free the strings a list binding's options own,
 *        the separator and the empty_text, and set both to NULL.
 *
 * @param[in,out] _options  the options whose strings to free.
 */
static
void
d_internal_template_free_list_options(
    struct dj_text_template_list_options* _options
);

/**
 * @brief Internal function to find a binding by key name.
 *
 * @param[in] _template    the template to search.
 * @param[in] _key         the key name to find.
 * @param[in] _key_length  the key's length in bytes.
 * @return the index of the binding if found, or -1 if not found.
 */
static
int
d_internal_template_find_binding(
    const struct dj_text_template* _template,
    const char*                    _key,
    size_t                         _key_length
);

/**
 * @brief Ensures the binding array has room for at least one more binding,
 *        growing it when it is full; on failure the array is left as it was.
 *
 * @param[in,out] _template  the template whose binding array to grow if needed.
 * @return D_TEXT_TEMPLATE_SUCCESS on success, or
 *         D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED if the new array could not be
 *         allocated.
 */
static
enum dj_text_template_error
d_internal_template_ensure_capacity(
    struct dj_text_template* _template
);

/**
 * @brief Resolves a binding to its final string value. For string bindings,
 *        duplicates and returns the value. For template bindings, returns the
 *        empty string for now. For function bindings, invokes the user
 *        callback. For list bindings, iterates and concatenates rendered items
 *        with optional separators. Tracks nesting depth against the template's
 *        max_nesting_depth to prevent infinite recursion.
 *
 * @param[in]  _template  the parent template (for max_nesting_depth).
 * @param[in]  _binding   the binding to resolve.
 * @param[out] _result    pointer to receive the resolved string
 *                        (heap-allocated); caller must free this.
 * @param[out] _length    pointer to receive the length of the result.
 * @param[in]  _depth     current nesting depth for recursion protection.
 * @return D_TEXT_TEMPLATE_SUCCESS on success, or an appropriate error code.
 */
static
enum dj_text_template_error
d_internal_template_resolve_value(
    const struct dj_text_template*         _template,
    const struct dj_text_template_binding* _binding,
    char**                                 _result,
    size_t*                                _length,
    size_t                                 _depth
);

/**
 * @brief Builds a dj_str_interp_context from a template's bindings by
 *        constructing marker-wrapped keys (prefix + key + suffix) and resolving
 *        all values (including nested templates and function callbacks).
 *
 * @param[in] _template  the template whose bindings to resolve.
 * @param[in] _context   the str_interp context to populate.
 * @param[in] _depth     current nesting depth for recursion protection.
 * @return D_TEXT_TEMPLATE_SUCCESS on success, or an appropriate error code.
 */
static
enum dj_text_template_error
d_internal_template_build_interp_context(
    const struct dj_text_template* _template,
    struct dj_str_interp_context*  _context,
    size_t                         _depth
);

/**
 * @brief Formats _number into _buf as a decimal string with left-padding. The
 *        result is at least _width characters wide, padded with _pad_char on
 *        the left. The buffer must be large enough to hold the result plus a
 *        null terminator.
 *
 * @param[out] _buf       destination buffer.
 * @param[in]  _buf_size  size of _buf in bytes.
 * @param[in]  _number    the number to format.
 * @param[in]  _width     minimum output width (0 = no padding).
 * @param[in]  _pad_char  character used for left-padding.
 */
static
void
d_internal_template_format_padded(
    char*  _buf,
    size_t _buf_size,
    size_t _number,
    size_t _width,
    char   _pad_char
);

/**
 * @brief Returns the number of decimal digits needed to represent _value.
 *        Returns 1 for _value == 0.
 *
 * @param[in] _value  the unsigned integer to measure.
 * @return the number of decimal digits.
 */
static
size_t
d_internal_template_digit_count(
    size_t _value
);


//==============================================================================
// 2.  TEMPLATE LIFECYCLE
//==============================================================================

/*
d_text_template_new
  The binding array's size is checked before anything is allocated; then the
template, its array of the default capacity, zeroed, and copies of the default
markers, each failure freeing what came before it.
*/
struct dj_text_template*
d_text_template_new(void)
{
    size_t bytes = 0;

    // the binding array's size, checked before anything is allocated
    if (d_ckd_mul(&bytes,
                  D_TEXT_TEMPLATE_DEFAULT_BINDING_CAPACITY,
                  sizeof(struct dj_text_template_binding)))
    {
        return NULL;
    }

    struct dj_text_template* tmpl = malloc(sizeof(struct dj_text_template));

    // check if allocation succeeded
    if (!tmpl)
    {
        return NULL;
    }

    // allocate the binding array
    tmpl->bindings = malloc(bytes);
    if (!tmpl->bindings)
    {
        free(tmpl);

        return NULL;
    }

    // zero out the binding array
    d_memset(tmpl->bindings,
             0,
             bytes);

    tmpl->binding_count    = 0;
    tmpl->binding_capacity = D_TEXT_TEMPLATE_DEFAULT_BINDING_CAPACITY;
    tmpl->max_nesting_depth = D_TEXT_TEMPLATE_DEFAULT_NESTING_DEPTH;
    tmpl->format = NULL;

    // set default markers (heap-allocated via d_strdup)
    tmpl->marker.prefix = d_strdup(D_TEXT_TEMPLATE_DEFAULT_PREFIX);
    if (!tmpl->marker.prefix)
    {
        free(tmpl->bindings);
        free(tmpl);

        return NULL;
    }

    tmpl->marker.prefix_length = strlen(D_TEXT_TEMPLATE_DEFAULT_PREFIX);

    tmpl->marker.suffix = d_strdup(D_TEXT_TEMPLATE_DEFAULT_SUFFIX);
    if (!tmpl->marker.suffix)
    {
        free(tmpl->marker.prefix);
        free(tmpl->bindings);
        free(tmpl);

        return NULL;
    }

    tmpl->marker.suffix_length = strlen(D_TEXT_TEMPLATE_DEFAULT_SUFFIX);

    return tmpl;
}

/*
d_text_template_new_with_markers
  d_text_template_new, then d_text_template_set_markers; a refused marker frees
the template.
*/
struct dj_text_template*
d_text_template_new_with_markers(
    const char* _prefix,
    const char* _suffix
)
{
    // validate parameters
    if ( (!_prefix) ||
         (!_suffix) )
    {
        return NULL;
    }

    struct dj_text_template* tmpl = d_text_template_new();

    // check if base allocation succeeded
    if (!tmpl)
    {
        return NULL;
    }

    // set custom markers
    if (d_text_template_set_markers(tmpl,
                                    _prefix,
                                    _suffix) != D_TEXT_TEMPLATE_SUCCESS)
    {
        d_text_template_free(tmpl);

        return NULL;
    }

    return tmpl;
}

/*
d_internal_template_free_binding
  The key, then the value through d_internal_template_free_value, so a binding
freed twice, or freed and then filled again, holds no pointer it does not own.
*/
static
void
d_internal_template_free_binding(
    struct dj_text_template_binding* _binding
)
{
    // free the key
    if (_binding->key)
    {
        free(_binding->key);
        _binding->key = NULL;
    }

    _binding->key_length = 0;
    d_internal_template_free_value(_binding);

    return;
}

/*
d_internal_template_free_value
  The value is a union, so every member is cleared after the frees: a string's
text shares its storage with a nested template's pointer, a function and a
list's item template, none of which the binding owns, and a stale one read as a
string's text would be freed as if it were.
*/
static
void
d_internal_template_free_value(
    struct dj_text_template_binding* _binding
)
{
    if (_binding->type == D_TEXT_TEMPLATE_BINDING_STRING)
    {
        free(_binding->value.string.text);
    }
    else if (_binding->type == D_TEXT_TEMPLATE_BINDING_LIST)
    {
        d_internal_template_free_list_options(&_binding->value.list.options);
    }

    d_memset(&_binding->value,
             0,
             sizeof(_binding->value));
    _binding->type = D_TEXT_TEMPLATE_BINDING_STRING;

    return;
}

/*
d_internal_template_free_list_options
  The strings are const in the options' type, but the binding copied them, so
the casts for free drop a const that never applied to them.
*/
static
void
d_internal_template_free_list_options(
    struct dj_text_template_list_options* _options
)
{
    free((void*)_options->separator);
    _options->separator = NULL;

    free((void*)_options->empty_text);
    _options->empty_text = NULL;

    return;
}

/*
d_text_template_free
  Frees the markers, each binding's resources, the binding array, the format
and the template.
*/
void
d_text_template_free(
    struct dj_text_template* _template
)
{
    if (_template)
    {
        // free marker strings
        if (_template->marker.prefix)
        {
            free(_template->marker.prefix);
        }

        if (_template->marker.suffix)
        {
            free(_template->marker.suffix);
        }

        // free all binding resources
        for (size_t i = 0; i < _template->binding_count; i++)
        {
            d_internal_template_free_binding(&_template->bindings[i]);
        }

        // free the binding array
        if (_template->bindings)
        {
            free(_template->bindings);
        }

        free(_template->format);
        free(_template);
    }

    return;
}

/*
d_text_template_clear
  Frees each binding's resources and zeroes the array's slots; the array, its
capacity, the markers and the format stay.
*/
void
d_text_template_clear(
    struct dj_text_template* _template
)
{
    if (_template)
    {
        // free all binding resources
        for (size_t i = 0; i < _template->binding_count; i++)
        {
            d_internal_template_free_binding(&_template->bindings[i]);
        }

        // zero out the binding slots
        d_memset(_template->bindings,
                 0,
                 _template->binding_capacity
                 * sizeof(struct dj_text_template_binding));
        _template->binding_count = 0;
    }

    return;
}


//==============================================================================
// 3.  MARKER CONFIGURATION
//==============================================================================

/*
d_text_template_set_markers
  Copies both new markers before freeing the old, so a failed allocation leaves
the template's markers as they were.
*/
enum dj_text_template_error
d_text_template_set_markers(
    struct dj_text_template* _template,
    const char*              _prefix,
    const char*              _suffix
)
{
    // validate parameters
    if ( (!_template)  ||
         (!_prefix)    ||
         (!_suffix) )
    {
        return D_TEXT_TEMPLATE_ERROR_NULL_PARAM;
    }

    size_t prefix_len = strlen(_prefix);
    size_t suffix_len = strlen(_suffix);

    // validate lengths (empty markers are invalid)
    if ( (prefix_len == 0) ||
         (suffix_len == 0) )
    {
        return D_TEXT_TEMPLATE_ERROR_INVALID_MARKER;
    }

    // duplicate new markers before freeing old ones
    char* new_prefix = d_strdup(_prefix);
    if (!new_prefix)
    {
        return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
    }

    char* new_suffix = d_strdup(_suffix);
    if (!new_suffix)
    {
        free(new_prefix);

        return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
    }

    // free old markers
    if (_template->marker.prefix)
    {
        free(_template->marker.prefix);
    }

    if (_template->marker.suffix)
    {
        free(_template->marker.suffix);
    }

    // assign new markers
    _template->marker.prefix        = new_prefix;
    _template->marker.prefix_length = prefix_len;
    _template->marker.suffix        = new_suffix;
    _template->marker.suffix_length = suffix_len;

    return D_TEXT_TEMPLATE_SUCCESS;
}

/*
d_text_template_get_prefix
  The template's own copy.
*/
const char*
d_text_template_get_prefix(
    const struct dj_text_template* _template
)
{
    if (!_template)
    {
        return NULL;
    }

    return _template->marker.prefix;
}

/*
d_text_template_get_suffix
  The template's own copy.
*/
const char*
d_text_template_get_suffix(
    const struct dj_text_template* _template
)
{
    if (!_template)
    {
        return NULL;
    }

    return _template->marker.suffix;
}


//==============================================================================
// 4.  NESTING DEPTH CONFIGURATION
//==============================================================================

/*
d_text_template_set_max_depth
  Stores the depth; it is read at render.
*/
enum dj_text_template_error
d_text_template_set_max_depth(
    struct dj_text_template* _template,
    size_t                   _depth
)
{
    if (!_template)
    {
        return D_TEXT_TEMPLATE_ERROR_NULL_PARAM;
    }

    _template->max_nesting_depth = _depth;

    return D_TEXT_TEMPLATE_SUCCESS;
}

/*
d_text_template_get_max_depth
  The stored depth.
*/
size_t
d_text_template_get_max_depth(
    const struct dj_text_template* _template
)
{
    if (!_template)
    {
        return 0;
    }

    return _template->max_nesting_depth;
}

/*
d_text_template_set_format
  Copies the new format before freeing the old, so a failed allocation leaves
the template's format as it was.
*/
enum dj_text_template_error
d_text_template_set_format(
    struct dj_text_template* _template,
    const char*              _format
)
{
    // validate parameters
    if (!_template)
    {
        return D_TEXT_TEMPLATE_ERROR_NULL_PARAM;
    }

    char* copy = NULL;

    if (_format)
    {
        copy = d_strdup(_format);

        if (!copy)
        {
            return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
        }
    }

    free(_template->format);
    _template->format = copy;

    return D_TEXT_TEMPLATE_SUCCESS;
}

/*
d_text_template_get_format
  The template's own copy.
*/
const char*
d_text_template_get_format(
    const struct dj_text_template* _template
)
{
    if (!_template)
    {
        return NULL;
    }

    return _template->format;
}


//==============================================================================
// 5.  INTERNAL: BINDING ARRAY CAPACITY MANAGEMENT
//==============================================================================

/*
d_internal_template_ensure_capacity
  Doubles the capacity, or raises it to the default capacity if that is more;
the doubling and the new array's size in bytes are each checked for overflow
before anything is allocated. The bindings are copied into the new array, its
other slots zeroed, and the old array freed last.
*/
static
enum dj_text_template_error
d_internal_template_ensure_capacity(
    struct dj_text_template* _template
)
{
    size_t new_capacity = 0;
    size_t bytes        = 0;

    // check if there is room
    if (_template->binding_count < _template->binding_capacity)
    {
        return D_TEXT_TEMPLATE_SUCCESS;
    }

    // double the capacity; a capacity that cannot double cannot grow
    if (d_ckd_mul(&new_capacity,
                  _template->binding_capacity,
                  2))
    {
        return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
    }

    if (new_capacity < D_TEXT_TEMPLATE_DEFAULT_BINDING_CAPACITY)
    {
        new_capacity = D_TEXT_TEMPLATE_DEFAULT_BINDING_CAPACITY;
    }

    // the new array's size, checked before it is allocated
    if (d_ckd_mul(&bytes,
                  new_capacity,
                  sizeof(struct dj_text_template_binding)))
    {
        return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
    }

    // allocate new binding array
    struct dj_text_template_binding* new_bindings = malloc(bytes);
    if (!new_bindings)
    {
        return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
    }

    // copy existing bindings; this size and the next are below bytes, since
    // binding_count was the old capacity, which is less than new_capacity
    if ( (_template->bindings) &&
         (_template->binding_count > 0) )
    {
        d_memcpy(new_bindings,
                 _template->bindings,
                 _template->binding_count
                 * sizeof(struct dj_text_template_binding));
    }

    // zero the new slots
    d_memset(new_bindings + _template->binding_count,
             0,
             (new_capacity - _template->binding_count)
             * sizeof(struct dj_text_template_binding));

    // free old array and assign new
    free(_template->bindings);
    _template->bindings         = new_bindings;
    _template->binding_capacity = new_capacity;

    return D_TEXT_TEMPLATE_SUCCESS;
}


//==============================================================================
// 6.  INTERNAL: BINDING LOOKUP
//==============================================================================

/*
d_internal_template_find_binding
  A linear search in binding order, each key compared by its length and its
bytes with d_strequals. The caller measures the key: by the length it was given
for d_text_template_bind_string_n, and with strlen for a key that is a C string.
*/
static
int
d_internal_template_find_binding(
    const struct dj_text_template* _template,
    const char*                    _key,
    size_t                         _key_length
)
{
    // search through all bindings using d_strequals
    for (size_t i = 0; i < _template->binding_count; i++)
    {
        if (d_strequals(_template->bindings[i].key,
                        _template->bindings[i].key_length,
                        _key,
                        _key_length))
        {
            return (int)i;
        }
    }

    return -1;
}


//==============================================================================
// 7.  BINDING MANAGEMENT
//==============================================================================

/*
d_text_template_bind_string
  d_text_template_bind_string_n over the key's and the value's lengths.
*/
enum dj_text_template_error
d_text_template_bind_string(
    struct dj_text_template* _template,
    const char*              _key,
    const char*              _value
)
{
    // validate parameters
    if ( (!_template)  ||
         (!_key)       ||
         (!_value) )
    {
        return D_TEXT_TEMPLATE_ERROR_NULL_PARAM;
    }

    size_t key_len   = strlen(_key);
    size_t value_len = strlen(_value);

    return d_text_template_bind_string_n(_template,
                                         _key,
                                         key_len,
                                         _value,
                                         value_len);
}

/*
d_text_template_bind_string_n
  The key is found by the length given, as it is stored. A key already bound
keeps its slot and its key, and takes the value's first _value_length bytes,
copied before the old value is freed so that a failure leaves it in place.
Otherwise the array grows if it must, and the key and the value are each copied
into an allocation of their own before the binding is appended.
*/
enum dj_text_template_error
d_text_template_bind_string_n(
    struct dj_text_template* _template,
    const char*              _key,
    size_t                   _key_length,
    const char*              _value,
    size_t                   _value_length
)
{
    // validate parameters
    if ( (!_template)  ||
         (!_key)       ||
         (!_value) )
    {
        return D_TEXT_TEMPLATE_ERROR_NULL_PARAM;
    }

    // a key already bound keeps its slot and its key; only the value changes
    int existing = d_internal_template_find_binding(_template,
                                                    _key,
                                                    _key_length);
    if (existing >= 0)
    {
        // the new value is copied first, so a failure leaves the old in place
        char* value_copy = d_strndup(_value,
                                     _value_length);
        if (!value_copy)
        {
            return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
        }

        struct dj_text_template_binding* binding =
            &_template->bindings[existing];
        d_internal_template_free_value(binding);
        binding->value.string.text   = value_copy;
        binding->value.string.length = _value_length;

        return D_TEXT_TEMPLATE_SUCCESS;
    }

    // ensure there is room in the binding array
    enum dj_text_template_error err =
        d_internal_template_ensure_capacity(_template);
    if (err != D_TEXT_TEMPLATE_SUCCESS)
    {
        return err;
    }

    // duplicate key
    char* key_copy = d_strndup(_key,
                               _key_length);
    if (!key_copy)
    {
        return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
    }

    // duplicate value
    char* value_copy = d_strndup(_value,
                                 _value_length);
    if (!value_copy)
    {
        free(key_copy);

        return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
    }

    // add the binding
    struct dj_text_template_binding* binding =
        &_template->bindings[_template->binding_count];
    binding->key                 = key_copy;
    binding->key_length          = _key_length;
    binding->type                = D_TEXT_TEMPLATE_BINDING_STRING;
    binding->value.string.text   = value_copy;
    binding->value.string.length = _value_length;

    _template->binding_count++;

    return D_TEXT_TEMPLATE_SUCCESS;
}

/*
d_text_template_bind_template
  A key already bound keeps its slot and its key, its old value freed; nothing
is allocated, so nothing can fail. Otherwise the array grows if it must and the
binding is appended. The nested template is borrowed.
*/
enum dj_text_template_error
d_text_template_bind_template(
    struct dj_text_template* _template,
    const char*              _key,
    struct dj_text_template* _nested
)
{
    // validate parameters
    if ( (!_template)  ||
         (!_key)       ||
         (!_nested) )
    {
        return D_TEXT_TEMPLATE_ERROR_NULL_PARAM;
    }

    size_t key_len = strlen(_key);

    // a key already bound keeps its slot and its key; only the value changes
    int existing = d_internal_template_find_binding(_template,
                                                    _key,
                                                    key_len);
    if (existing >= 0)
    {
        struct dj_text_template_binding* binding =
            &_template->bindings[existing];
        d_internal_template_free_value(binding);
        binding->type       = D_TEXT_TEMPLATE_BINDING_TEMPLATE;
        binding->value.tmpl = _nested;

        return D_TEXT_TEMPLATE_SUCCESS;
    }

    // ensure there is room in the binding array
    enum dj_text_template_error err =
        d_internal_template_ensure_capacity(_template);
    if (err != D_TEXT_TEMPLATE_SUCCESS)
    {
        return err;
    }

    // duplicate key
    char* key_copy = d_strndup(_key,
                               key_len);
    if (!key_copy)
    {
        return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
    }

    // add the binding
    struct dj_text_template_binding* binding =
        &_template->bindings[_template->binding_count];
    binding->key        = key_copy;
    binding->key_length = key_len;
    binding->type       = D_TEXT_TEMPLATE_BINDING_TEMPLATE;
    binding->value.tmpl = _nested;

    _template->binding_count++;

    return D_TEXT_TEMPLATE_SUCCESS;
}

/*
d_text_template_bind_function
  As d_text_template_bind_template, the slot holding the callback and its
context.
*/
enum dj_text_template_error
d_text_template_bind_function(
    struct dj_text_template* _template,
    const char*              _key,
    dj_text_template_fn      _fn,
    void*                    _context
)
{
    // validate parameters
    if ( (!_template)  ||
         (!_key)       ||
         (!_fn) )
    {
        return D_TEXT_TEMPLATE_ERROR_NULL_PARAM;
    }

    size_t key_len = strlen(_key);

    // a key already bound keeps its slot and its key; only the value changes
    int existing = d_internal_template_find_binding(_template,
                                                    _key,
                                                    key_len);
    if (existing >= 0)
    {
        struct dj_text_template_binding* binding =
            &_template->bindings[existing];
        d_internal_template_free_value(binding);
        binding->type                   = D_TEXT_TEMPLATE_BINDING_FUNCTION;
        binding->value.function.fn      = _fn;
        binding->value.function.context = _context;

        return D_TEXT_TEMPLATE_SUCCESS;
    }

    // ensure there is room in the binding array
    enum dj_text_template_error err =
        d_internal_template_ensure_capacity(_template);
    if (err != D_TEXT_TEMPLATE_SUCCESS)
    {
        return err;
    }

    // duplicate key
    char* key_copy = d_strndup(_key,
                               key_len);
    if (!key_copy)
    {
        return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
    }

    // add the binding
    struct dj_text_template_binding* binding =
        &_template->bindings[_template->binding_count];
    binding->key                    = key_copy;
    binding->key_length             = key_len;
    binding->type                   = D_TEXT_TEMPLATE_BINDING_FUNCTION;
    binding->value.function.fn      = _fn;
    binding->value.function.context = _context;

    _template->binding_count++;

    return D_TEXT_TEMPLATE_SUCCESS;
}

/**
 * @brief Copies a list binding's options, its strings deep.
 *
 * @param[out] _dst  the binding's options; zeroed first.
 * @param[in]  _src  the caller's options; NULL leaves the zeroed defaults.
 * @return D_TEXT_TEMPLATE_SUCCESS, or D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED
 *         with nothing left allocated.
 *
 * The numbers are copied as they are; the separator and the empty text are
 * each duplicated, and a failure to duplicate the second frees the first.
 */
static
enum dj_text_template_error
d_internal_template_copy_list_options(
    struct dj_text_template_list_options*       _dst,
    const struct dj_text_template_list_options* _src
)
{
    d_memset(_dst,
             0,
             sizeof(struct dj_text_template_list_options));

    if (!_src)
    {
        return D_TEXT_TEMPLATE_SUCCESS;
    }

    _dst->number_pad_width = _src->number_pad_width;
    _dst->number_pad_char  = _src->number_pad_char;
    _dst->number_from_zero = _src->number_from_zero;

    // deep-copy separator string
    if (_src->separator)
    {
        _dst->separator = d_strdup(_src->separator);
        if (!_dst->separator)
        {
            return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
        }
    }

    // deep-copy empty_text string
    if (_src->empty_text)
    {
        _dst->empty_text = d_strdup(_src->empty_text);
        if (!_dst->empty_text)
        {
            free((void*)_dst->separator);
            _dst->separator = NULL;

            return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
        }
    }

    return D_TEXT_TEMPLATE_SUCCESS;
}

/*
d_text_template_bind_list
  Rendering sequence for each item at index `i`:

  1. clear all bindings on _item_template

  2. bind auto-keys onto _item_template: _index : "0", "1", "2", ... (always
0-based) _number : "01", "02", ... (padded, 1-based default) _count : total
items as string (e.g., "21") _is_first : "1" if i == 0, else "0" _is_last : "1"
if i == count-1, else "0"

  3. invoke _bind_fn(i, _count, _item_template, _context)

  4. if _bind_fn returns false: abort, return LIST_CALLBACK_FAILED

  5. render _item_template with its bindings -> item string

  6. if render fails: abort, return LIST_ITEM_RENDER_FAILED

  7. append item string to output

  8. if i < _count - 1 and separator is set: append separator

  When _count is 0:

  - the callback is never invoked

  - if _options->empty_text is set, that string is appended

  - otherwise nothing is appended (the key expands to "")

  Ownership:

  - _item_template is not owned; caller must keep it alive until after the
parent template is rendered

  - _context is not owned; caller manages its lifetime

  - _options is copied at bind time (strings deep-copied via d_strdup); the
caller's struct need not outlive this call; NULL means defaults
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
)
{
    // validate parameters
    if ( (!_template)       ||
         (!_key)            ||
         (!_item_template)  ||
         (!_bind_fn) )
    {
        return D_TEXT_TEMPLATE_ERROR_NULL_PARAM;
    }

    size_t key_len = strlen(_key);

    // the options are copied first, so a failure leaves the template as it was
    struct dj_text_template_list_options options;  // filled before it is read

    enum dj_text_template_error err =
        d_internal_template_copy_list_options(&options,
                                              _options);
    if (err != D_TEXT_TEMPLATE_SUCCESS)
    {
        return err;
    }

    // a key already bound keeps its slot and its key; only the value changes
    int existing = d_internal_template_find_binding(_template,
                                                    _key,
                                                    key_len);

    struct dj_text_template_binding* binding = NULL;
    if (existing >= 0)
    {
        binding = &_template->bindings[existing];
        d_internal_template_free_value(binding);
    }
    else
    {
        // ensure there is room in the binding array
        err = d_internal_template_ensure_capacity(_template);
        if (err != D_TEXT_TEMPLATE_SUCCESS)
        {
            d_internal_template_free_list_options(&options);

            return err;
        }

        // duplicate key
        char* key_copy = d_strndup(_key,
                                   key_len);
        if (!key_copy)
        {
            d_internal_template_free_list_options(&options);

            return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
        }

        binding             = &_template->bindings[_template->binding_count];
        binding->key        = key_copy;
        binding->key_length = key_len;
    }

    // populate the value
    binding->type                     = D_TEXT_TEMPLATE_BINDING_LIST;
    binding->value.list.item_template = _item_template;
    binding->value.list.count         = _count;
    binding->value.list.bind_fn       = _bind_fn;
    binding->value.list.context       = _context;
    binding->value.list.options       = options;

    // only increment count if this was a new binding
    if (existing < 0)
    {
        _template->binding_count++;
    }

    return D_TEXT_TEMPLATE_SUCCESS;
}

/*
d_text_template_unbind
  Frees the binding's resources, moves every later binding down one slot to keep
the array in order, and zeroes the slot left at the end.
*/
enum dj_text_template_error
d_text_template_unbind(
    struct dj_text_template* _template,
    const char*              _key
)
{
    // validate parameters
    if ( (!_template) ||
         (!_key) )
    {
        return D_TEXT_TEMPLATE_ERROR_NULL_PARAM;
    }

    // find the binding
    size_t key_len = strlen(_key);
    int    index   = d_internal_template_find_binding(_template,
                                                      _key,
                                                      key_len);
    if (index < 0)
    {
        return D_TEXT_TEMPLATE_ERROR_KEY_NOT_FOUND;
    }

    // free binding resources
    d_internal_template_free_binding(&_template->bindings[index]);

    // shift remaining bindings down
    for (size_t i = (size_t)index; i < _template->binding_count - 1; i++)
    {
        _template->bindings[i] = _template->bindings[i + 1];
    }

    // clear the last slot and decrement count
    d_memset(&_template->bindings[_template->binding_count - 1],
             0,
             sizeof(struct dj_text_template_binding));
    _template->binding_count--;

    return D_TEXT_TEMPLATE_SUCCESS;
}

/*
d_text_template_update_string
  Copies the new value first, so a failed allocation leaves the old value in
place; then frees the old.
*/
enum dj_text_template_error
d_text_template_update_string(
    struct dj_text_template* _template,
    const char*              _key,
    const char*              _value
)
{
    // validate parameters
    if ( (!_template)  ||
         (!_key)       ||
         (!_value) )
    {
        return D_TEXT_TEMPLATE_ERROR_NULL_PARAM;
    }

    // find the binding
    size_t key_len = strlen(_key);
    int    index   = d_internal_template_find_binding(_template,
                                                      _key,
                                                      key_len);
    if (index < 0)
    {
        return D_TEXT_TEMPLATE_ERROR_KEY_NOT_FOUND;
    }

    // duplicate new value
    size_t value_len  = strlen(_value);
    char*  value_copy = d_strndup(_value,
                                  value_len);
    if (!value_copy)
    {
        return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
    }

    // free what the old value owned, whatever its type, then set the new
    struct dj_text_template_binding* binding = &_template->bindings[index];
    d_internal_template_free_value(binding);
    binding->value.string.text   = value_copy;
    binding->value.string.length = value_len;

    return D_TEXT_TEMPLATE_SUCCESS;
}

/*
d_text_template_has_binding
  A lookup by key.
*/
bool
d_text_template_has_binding(
    const struct dj_text_template* _template,
    const char*                    _key
)
{
    // validate parameters
    if ( (!_template) ||
         (!_key) )
    {
        return false;
    }

    size_t key_len = strlen(_key);

    return d_internal_template_find_binding(_template,
                                            _key,
                                            key_len) >= 0;
}

/*
d_text_template_binding_count
  The stored count.
*/
size_t
d_text_template_binding_count(
    const struct dj_text_template* _template
)
{
    if (!_template)
    {
        return 0;
    }

    return _template->binding_count;
}


//==============================================================================
// 8.  INTERNAL: NUMBER FORMATTING HELPERS
//==============================================================================

/*
d_internal_template_digit_count
  Divides by ten until nothing is left; zero, which the loop would count as no
digits, is one.
*/
static
size_t
d_internal_template_digit_count(
    size_t _value
)
{
    if (_value == 0)
    {
        return 1;
    }

    size_t digits = 0;

    // count digits by dividing
    while (_value > 0)
    {
        _value /= 10;
        digits++;
    }

    return digits;
}

/*
d_internal_template_format_padded
  Writes from the right: the terminator at the width, then the digits, lowest
first, then the padding. A width the buffer cannot hold is cut to the buffer's,
and the digits cut are the highest, so the number comes out whole only when the
buffer holds its width.
*/
static
void
d_internal_template_format_padded(
    char*  _buf,
    size_t _buf_size,
    size_t _number,
    size_t _width,
    char   _pad_char
)
{
    if ( (!_buf) ||
         (_buf_size == 0) )
    {
        return;
    }

    size_t digits       = d_internal_template_digit_count(_number);
    size_t actual_width = (digits > _width) ? digits : _width;

    // ensure buffer is large enough
    if (actual_width >= _buf_size)
    {
        actual_width = _buf_size - 1;
    }

    // null-terminate
    _buf[actual_width] = '\0';

    // fill digits from right to left
    size_t pos  = actual_width;
    size_t temp = _number;

    // write at least one digit
    do
    {
        if (pos == 0)
        {
            break;
        }

        pos--;
        _buf[pos] = (char)('0' + (temp % 10));
        temp /= 10;
    } while (temp > 0);

    // fill remaining positions with pad character
    while (pos > 0)
    {
        pos--;
        _buf[pos] = _pad_char;
    }

    return;
}


//==============================================================================
// 9.  INTERNAL: BINDING RESOLUTION
//==============================================================================

/**
 * @brief Gives the caller an empty, terminated heap string: what a nested
 *        template with no format resolves to, and an empty list with no text
 *        for one.
 *
 * @param[out] _result  pointer to receive the string; caller must free this.
 * @param[out] _length  pointer to receive its length, 0.
 * @return D_TEXT_TEMPLATE_SUCCESS on success, or
 *         D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED.
 */
static
enum dj_text_template_error
d_internal_template_resolve_empty(
    char**  _result,
    size_t* _length
)
{
    char* resolved = malloc(1);

    if (!resolved)
    {
        return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
    }

    resolved[0] = '\0';
    *_result    = resolved;
    *_length    = 0;

    return D_TEXT_TEMPLATE_SUCCESS;
}

/**
 * @brief Gives the caller a heap copy of the first _count bytes of _text: what
 *        a string binding resolves to, and an empty list with text for one.
 *
 * @param[in]  _text    the text to copy.
 * @param[in]  _count   how many of its bytes.
 * @param[out] _result  pointer to receive the copy; caller must free this.
 * @param[out] _length  pointer to receive _count.
 * @return D_TEXT_TEMPLATE_SUCCESS on success, or
 *         D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED.
 */
static
enum dj_text_template_error
d_internal_template_resolve_copy(
    const char* _text,
    size_t      _count,
    char**      _result,
    size_t*     _length
)
{
    char* resolved = d_strndup(_text,
                               _count);

    if (!resolved)
    {
        return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
    }

    *_result = resolved;
    *_length = _count;

    return D_TEXT_TEMPLATE_SUCCESS;
}

/**
 * @brief Resolves a function binding: its callback's text is the value.
 *
 * @param[in]  _binding  the function binding.
 * @param[out] _result   pointer to receive the callback's text; caller must
 *                       free this.
 * @param[out] _length   pointer to receive its length.
 * @return D_TEXT_TEMPLATE_SUCCESS on success, or
 *         D_TEXT_TEMPLATE_ERROR_FUNCTION_FAILED if there is no callback or it
 *         fails.
 */
static
enum dj_text_template_error
d_internal_template_resolve_function(
    const struct dj_text_template_binding* _binding,
    char**                                 _result,
    size_t*                                _length
)
{
    if (!_binding->value.function.fn)
    {
        return D_TEXT_TEMPLATE_ERROR_FUNCTION_FAILED;
    }

    char*                       resolved = NULL;
    enum dj_text_template_error err      =
        _binding->value.function.fn(_binding->value.function.context,
                                    &resolved);

    // a callback that gives no text has failed too
    if ( (err != D_TEXT_TEMPLATE_SUCCESS) ||
         (!resolved) )
    {
        return D_TEXT_TEMPLATE_ERROR_FUNCTION_FAILED;
    }

    *_result = resolved;
    *_length = strlen(resolved);

    return D_TEXT_TEMPLATE_SUCCESS;
}

/**
 * @brief Binds one of an item's automatic keys to a number.
 *
 * @param[in,out] _item      the list's item template.
 * @param[in]     _key       the key.
 * @param[in]     _number    the number.
 * @param[in]     _width     its least width.
 * @param[in]     _pad_char  what fills it up to that.
 * @return D_TEXT_TEMPLATE_SUCCESS on success, or
 *         D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED.
 */
static
enum dj_text_template_error
d_internal_template_list_bind_number(
    struct dj_text_template* _item,
    const char*              _key,
    size_t                   _number,
    size_t                   _width,
    char                     _pad_char
)
{
    char   room[32];  // filled before it is read
    char*  text   = room;
    size_t digits = d_internal_template_digit_count(_number);
    size_t length = (digits > _width) ? digits : _width;

    // any number fits, but a width asked for may be wider
    if (length >= sizeof(room))
    {
        text = (length < SIZE_MAX) ? (char*)malloc(length + 1) : NULL;
    }

    if (!text)
    {
        return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
    }

    d_internal_template_format_padded(text,
                                      length + 1,
                                      _number,
                                      _width,
                                      _pad_char);

    enum dj_text_template_error err = d_text_template_bind_string(_item,
                                                                  _key,
                                                                  text);

    if (text != room)
    {
        free(text);
    }

    return err;
}

/**
 * @brief Clears a list's item template and binds one item's automatic keys:
 *        _index, _number, _count, _is_first and _is_last. _number counts from 0
 *        or 1 as the list's options say, padded to their width with their
 *        character: by default, to the count's digits with '0'.
 *
 * @param[in,out] _item     the list's item template.
 * @param[in]     _index    the item's index, from 0.
 * @param[in]     _count    the number of items.
 * @param[in]     _options  the list's options.
 * @return D_TEXT_TEMPLATE_SUCCESS on success, or
 *         D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED, some keys then not bound.
 */
static
enum dj_text_template_error
d_internal_template_list_bind_keys(
    struct dj_text_template*                    _item,
    size_t                                      _index,
    size_t                                      _count,
    const struct dj_text_template_list_options* _options
)
{
    d_text_template_clear(_item);

    size_t pad_width = (_options->number_pad_width != 0)
                           ? _options->number_pad_width
                           : d_internal_template_digit_count(_count);
    char   pad_char  = (_options->number_pad_char != '\0')
                           ? _options->number_pad_char
                           : '0';
    size_t number    = (_options->number_from_zero) ? _index : (_index + 1);

    // the index and the count as they are; the number padded
    enum dj_text_template_error err =
        d_internal_template_list_bind_number(_item,
                                             "_index",
                                             _index,
                                             0,
                                             '0');

    if (err == D_TEXT_TEMPLATE_SUCCESS)
    {
        err = d_internal_template_list_bind_number(_item,
                                                   "_number",
                                                   number,
                                                   pad_width,
                                                   pad_char);
    }

    if (err == D_TEXT_TEMPLATE_SUCCESS)
    {
        err = d_internal_template_list_bind_number(_item,
                                                   "_count",
                                                   _count,
                                                   0,
                                                   '0');
    }

    if (err == D_TEXT_TEMPLATE_SUCCESS)
    {
        err = d_text_template_bind_string(_item,
                                          "_is_first",
                                          (_index == 0) ? "1" : "0");
    }

    if (err == D_TEXT_TEMPLATE_SUCCESS)
    {
        err = d_text_template_bind_string(_item,
                                          "_is_last",
                                          (_index == _count - 1) ? "1" : "0");
    }

    return err;
}

/**
 * @brief Builds the format an item without one renders through: each of the
 *        item template's keys, wrapped in its marker, in binding order.
 *
 * @param[in] _item  the list's item template, bound for this item.
 * @return the format, heap-allocated (caller must free it), or NULL if it
 *         cannot be allocated.
 */
static
char*
d_internal_template_list_item_format(
    const struct dj_text_template* _item
)
{
    size_t format_len = 0;

    for (size_t j = 0; j < _item->binding_count; j++)
    {
        format_len += _item->marker.prefix_length
                    + _item->bindings[j].key_length
                    + _item->marker.suffix_length;
    }

    char* format = malloc(format_len + 1);

    if (!format)
    {
        return NULL;
    }

    size_t pos = 0;

    for (size_t j = 0; j < _item->binding_count; j++)
    {
        d_memcpy(format + pos,
                 _item->marker.prefix,
                 _item->marker.prefix_length);
        pos += _item->marker.prefix_length;

        d_memcpy(format + pos,
                 _item->bindings[j].key,
                 _item->bindings[j].key_length);
        pos += _item->bindings[j].key_length;

        d_memcpy(format + pos,
                 _item->marker.suffix,
                 _item->marker.suffix_length);
        pos += _item->marker.suffix_length;
    }

    format[pos] = '\0';

    return format;
}

/**
 * @brief Renders a template that another one holds, through an interp context
 *        of its own, built at the binding's depth: d_text_template_render_alloc
 *        would restart the count at 0, and every level of nesting must count
 *        against the depth limit.
 *
 * @param[in]  _held    the nested template, or the list's item template.
 * @param[in]  _format  the format to render it through.
 * @param[in]  _depth   the binding's nesting depth.
 * @param[out] _result  pointer to receive the text; caller must free this.
 * @return D_TEXT_TEMPLATE_SUCCESS on success, or an appropriate error code.
 */
static
enum dj_text_template_error
d_internal_template_render_held(
    const struct dj_text_template* _held,
    const char*                    _format,
    size_t                         _depth,
    char**                         _result
)
{
    struct dj_str_interp_context* context = d_str_interp_context_new();

    if (!context)
    {
        return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
    }

    enum dj_text_template_error err =
        d_internal_template_build_interp_context(_held,
                                                 context,
                                                 _depth);

    // substitute only if every binding resolved
    if ( (err == D_TEXT_TEMPLATE_SUCCESS) &&
         (d_str_interp_alloc(context,
                             _format,
                             _result) != D_STR_INTERP_SUCCESS) )
    {
        err = D_TEXT_TEMPLATE_ERROR_INTERP_FAILED;
    }

    d_str_interp_context_free(context);

    return err;
}

/**
 * @brief Renders one item of a list: through its template's format, or through
 *        one of its keys where it has none.
 *
 * @param[in,out] _item    the list's item template, bound for this item.
 * @param[in]     _depth   the list binding's nesting depth.
 * @param[out]    _result  pointer to receive the rendered item; caller must
 *                         free this.
 * @return D_TEXT_TEMPLATE_SUCCESS on success,
 *         D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED if the format cannot be
 *         allocated, or D_TEXT_TEMPLATE_ERROR_LIST_ITEM_RENDER_FAILED.
 */
static
enum dj_text_template_error
d_internal_template_list_render_item(
    struct dj_text_template* _item,
    size_t                   _depth,
    char**                   _result
)
{
    char* made = NULL;

    if (!_item->format)
    {
        made = d_internal_template_list_item_format(_item);

        if (!made)
        {
            return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
        }
    }

    const enum dj_text_template_error err =
        d_internal_template_render_held(_item,
                                        (made) ? made : _item->format,
                                        _depth,
                                        _result);

    free(made);

    return (err == D_TEXT_TEMPLATE_SUCCESS)
               ? D_TEXT_TEMPLATE_SUCCESS
               : D_TEXT_TEMPLATE_ERROR_LIST_ITEM_RENDER_FAILED;
}

/**
 * @brief Appends one item's text to a list's output, and the separator after it
 *        unless it is the last item. The output doubles until it holds the
 *        text, a separator and a terminator.
 *
 * @param[out]    _output     the output buffer; it may be replaced.
 * @param[in,out] _used       the bytes of it in use; advanced.
 * @param[in,out] _capacity   its size in bytes; grown.
 * @param[in]     _text       the item's text.
 * @param[in]     _separator  the separator, or NULL for none.
 * @param[in]     _sep_len    its length.
 * @param[in]     _last       nonzero for the last item, which no separator
 *                            follows.
 * @return D_TEXT_TEMPLATE_SUCCESS on success, or
 *         D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED, with the output unchanged
 *         and still the caller's to free.
 */
static
enum dj_text_template_error
d_internal_template_list_append(
    char**      _output,
    size_t*     _used,
    size_t*     _capacity,
    const char* _text,
    const char* _separator,
    size_t      _sep_len,
    int         _last
)
{
    size_t text_len = strlen(_text);

    // grow output buffer if needed
    while (*_used + text_len + _sep_len + 1 > *_capacity)
    {
        char* grown = malloc(*_capacity * 2);

        if (!grown)
        {
            return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
        }

        d_memcpy(grown,
                 *_output,
                 *_used);
        free(*_output);
        *_output    = grown;
        *_capacity *= 2;
    }

    d_memcpy(*_output + *_used,
             _text,
             text_len);
    *_used += text_len;

    // append separator between items
    if ( (!_last) &&
         (_sep_len > 0) )
    {
        d_memcpy(*_output + *_used,
                 _separator,
                 _sep_len);
        *_used += _sep_len;
    }

    return D_TEXT_TEMPLATE_SUCCESS;
}

/**
 * @brief Resolves an empty list: to its text for an empty list, or to nothing.
 *
 * @param[in]  _options  the list's options (empty_text).
 * @param[out] _result   pointer to receive the text; caller must free this.
 * @param[out] _length   pointer to receive its length.
 * @return D_TEXT_TEMPLATE_SUCCESS on success, or
 *         D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED.
 */
static
enum dj_text_template_error
d_internal_template_resolve_list_empty(
    const struct dj_text_template_list_options* _options,
    char**                                      _result,
    size_t*                                     _length
)
{
    size_t text_len = (_options->empty_text) ? strlen(_options->empty_text)
                                             : 0;

    if (text_len > 0)
    {
        return d_internal_template_resolve_copy(_options->empty_text,
                                                text_len,
                                                _result,
                                                _length);
    }

    return d_internal_template_resolve_empty(_result,
                                             _length);
}

/**
 * @brief Resolves a list binding: for each item, binds its automatic keys,
 *        calls the list's callback, renders the item and appends it, with the
 *        separator between items. An empty list resolves to its text for one,
 *        or to nothing.
 *
 * @param[in]  _binding  the list binding.
 * @param[out] _result   pointer to receive the list's text; caller must free
 *                       this.
 * @param[out] _length   pointer to receive its length.
 * @param[in]  _depth    the binding's nesting depth.
 * @return D_TEXT_TEMPLATE_SUCCESS on success, or an appropriate error code.
 */
static
enum dj_text_template_error
d_internal_template_resolve_list(
    const struct dj_text_template_binding* _binding,
    char**                                 _result,
    size_t*                                _length,
    size_t                                 _depth
)
{
    struct dj_text_template* item = _binding->value.list.item_template;
    size_t count = _binding->value.list.count;
    const struct dj_text_template_list_options* opts =
        &_binding->value.list.options;

    if (count == 0)
    {
        return d_internal_template_resolve_list_empty(opts,
                                                      _result,
                                                      _length);
    }

    size_t sep_len  = (opts->separator) ? strlen(opts->separator) : 0;
    size_t capacity = 256;
    char*  output   = malloc(capacity);

    if (!output)
    {
        return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
    }

    size_t                      used = 0;
    enum dj_text_template_error err  = D_TEXT_TEMPLATE_SUCCESS;

    for (size_t i = 0;
         ( (err == D_TEXT_TEMPLATE_SUCCESS) &&
           (i < count) );
         i++)
    {
        err = d_internal_template_list_bind_keys(item,
                                                 i,
                                                 count,
                                                 opts);

        // an item that lacks a key would be rendered without it
        if (err != D_TEXT_TEMPLATE_SUCCESS)
        {
            break;
        }

        // invoke the per-item callback
        if (!_binding->value.list.bind_fn(i,
                                          count,
                                          item,
                                          _binding->value.list.context))
        {
            err = D_TEXT_TEMPLATE_ERROR_LIST_CALLBACK_FAILED;

            break;
        }

        char* text = NULL;
        err        = d_internal_template_list_render_item(item,
                                                          _depth,
                                                          &text);

        if (err == D_TEXT_TEMPLATE_SUCCESS)
        {
            err = d_internal_template_list_append(&output,
                                                  &used,
                                                  &capacity,
                                                  text,
                                                  opts->separator,
                                                  sep_len,
                                                  (i == count - 1));
            free(text);
        }
    }

    if (err != D_TEXT_TEMPLATE_SUCCESS)
    {
        free(output);

        return err;
    }

    output[used] = '\0';
    *_result     = output;
    *_length     = used;

    return D_TEXT_TEMPLATE_SUCCESS;
}

/*
d_internal_template_resolve_value
  A dispatch on the binding's type to the resolve helpers above, the depth
checked once, here, before any of them runs, so templates that hold each other
end there. A nested template with no format resolves to the empty string.
*/
static
enum dj_text_template_error
d_internal_template_resolve_value(
    const struct dj_text_template*         _template,
    const struct dj_text_template_binding* _binding,
    char**                                 _result,
    size_t*                                _length,
    size_t                                 _depth
)
{
    // check nesting depth
    if (_depth >= _template->max_nesting_depth)
    {
        return D_TEXT_TEMPLATE_ERROR_NESTING_TOO_DEEP;
    }

    if (_binding->type == D_TEXT_TEMPLATE_BINDING_STRING)
    {
        return d_internal_template_resolve_copy(
                   _binding->value.string.text,
                   _binding->value.string.length,
                   _result,
                   _length);
    }

    if (_binding->type == D_TEXT_TEMPLATE_BINDING_TEMPLATE)
    {
        const struct dj_text_template* const nested = _binding->value.tmpl;

        if ( (!nested) ||
             (!nested->format) )
        {
            return d_internal_template_resolve_empty(_result,
                                                     _length);
        }

        const enum dj_text_template_error err =
            d_internal_template_render_held(nested,
                                            nested->format,
                                            _depth,
                                            _result);

        *_length = (err == D_TEXT_TEMPLATE_SUCCESS) ? strlen(*_result) : 0;

        return err;
    }

    if (_binding->type == D_TEXT_TEMPLATE_BINDING_FUNCTION)
    {
        return d_internal_template_resolve_function(_binding,
                                                    _result,
                                                    _length);
    }

    if (_binding->type == D_TEXT_TEMPLATE_BINDING_LIST)
    {
        return d_internal_template_resolve_list(_binding,
                                                _result,
                                                _length,
                                                _depth);
    }

    // unknown binding type
    return D_TEXT_TEMPLATE_ERROR_INTERP_FAILED;
}


//==============================================================================
// 10. INTERNAL: INTERP CONTEXT BUILDER
//==============================================================================

/*
d_internal_template_build_interp_context
  For each binding in order, the key wrapped in the markers is built in a buffer
of its own and the value resolved one level deeper; d_str_interp_add_specifier_n
copies both, and both buffers are freed before the next binding. A failure stops
at its binding, and what was added before it stays in the context, which the
caller frees.
*/
static
enum dj_text_template_error
d_internal_template_build_interp_context(
    const struct dj_text_template* _template,
    struct dj_str_interp_context*  _context,
    size_t                         _depth
)
{
    // process each binding
    for (size_t i = 0; i < _template->binding_count; i++)
    {
        // build the marked key: prefix + key + suffix
        size_t marked_key_len = _template->marker.prefix_length
                              + _template->bindings[i].key_length
                              + _template->marker.suffix_length;

        char* marked_key = malloc(marked_key_len + 1);
        if (!marked_key)
        {
            return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
        }

        // assemble: prefix
        d_memcpy(marked_key,
                 _template->marker.prefix,
                 _template->marker.prefix_length);

        // assemble: key
        d_memcpy(marked_key + _template->marker.prefix_length,
                 _template->bindings[i].key,
                 _template->bindings[i].key_length);

        // assemble: suffix
        d_memcpy(marked_key + _template->marker.prefix_length
                            + _template->bindings[i].key_length,
                 _template->marker.suffix,
                 _template->marker.suffix_length);

        marked_key[marked_key_len] = '\0';

        // resolve the binding value
        char*                       resolved_value = NULL;
        size_t                      resolved_len   = 0;
        enum dj_text_template_error tmpl_err       =
            d_internal_template_resolve_value(_template,
                                              &_template->bindings[i],
                                              &resolved_value,
                                              &resolved_len,
                                              _depth + 1);

        // check for resolution errors
        if (tmpl_err != D_TEXT_TEMPLATE_SUCCESS)
        {
            free(marked_key);

            return tmpl_err;
        }

        // add to the interp context
        enum dj_str_interp_error interp_err =
            d_str_interp_add_specifier_n(_context,
                                         marked_key,
                                         marked_key_len,
                                         resolved_value,
                                         resolved_len);

        free(marked_key);
        free(resolved_value);

        // check for interp errors
        if (interp_err != D_STR_INTERP_SUCCESS)
        {
            return D_TEXT_TEMPLATE_ERROR_INTERP_FAILED;
        }
    }

    return D_TEXT_TEMPLATE_SUCCESS;
}


//==============================================================================
// 11. RENDERING (TEMPLATE EXPANSION)
//==============================================================================

/*
d_text_template_render
  A str_interp context made for the call and filled from the bindings, each key
wrapped in the markers and each nested or function binding rendered to its text;
then d_str_interp into the caller's buffer, its errors translated, and the
context freed whatever the result.
*/
enum dj_text_template_error
d_text_template_render(
    const struct dj_text_template* _template,
    const char*                    _format,
    char*                          _buffer,
    size_t                         _buffer_size
)
{
    // validate parameters
    if ( (!_template)  ||
         (!_format)    ||
         (!_buffer) )
    {
        return D_TEXT_TEMPLATE_ERROR_NULL_PARAM;
    }

    // check buffer size
    if (_buffer_size == 0)
    {
        return D_TEXT_TEMPLATE_ERROR_BUFFER_TOO_SMALL;
    }

    // create an interp context and populate from bindings
    struct dj_str_interp_context* context = d_str_interp_context_new();
    if (!context)
    {
        return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
    }

    // build the interp context with marker-wrapped keys
    enum dj_text_template_error tmpl_err =
        d_internal_template_build_interp_context(_template,
                                                 context,
                                                 0);
    if (tmpl_err != D_TEXT_TEMPLATE_SUCCESS)
    {
        d_str_interp_context_free(context);

        return tmpl_err;
    }

    // perform the substitution via str_interp
    enum dj_str_interp_error interp_err = d_str_interp(context,
                                                       _buffer,
                                                       _buffer_size,
                                                       _format);

    d_str_interp_context_free(context);

    // translate interp errors to template errors
    if (interp_err != D_STR_INTERP_SUCCESS)
    {
        if (interp_err == D_STR_INTERP_ERROR_BUFFER_TOO_SMALL)
        {
            return D_TEXT_TEMPLATE_ERROR_BUFFER_TOO_SMALL;
        }

        return D_TEXT_TEMPLATE_ERROR_INTERP_FAILED;
    }

    return D_TEXT_TEMPLATE_SUCCESS;
}

/*
d_text_template_render_alloc
  A str_interp context made for the call and filled from the bindings, each key
wrapped in the markers and each nested or function binding rendered to its text;
then d_str_interp_alloc, its errors translated, and the context freed whatever
the result.
*/
enum dj_text_template_error
d_text_template_render_alloc(
    const struct dj_text_template* _template,
    const char*                    _format,
    char**                         _result
)
{
    // validate parameters
    if ( (!_template)  ||
         (!_format)    ||
         (!_result) )
    {
        return D_TEXT_TEMPLATE_ERROR_NULL_PARAM;
    }

    // create an interp context and populate from bindings
    struct dj_str_interp_context* context = d_str_interp_context_new();
    if (!context)
    {
        return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
    }

    // build the interp context with marker-wrapped keys
    enum dj_text_template_error tmpl_err =
        d_internal_template_build_interp_context(_template,
                                                 context,
                                                 0);
    if (tmpl_err != D_TEXT_TEMPLATE_SUCCESS)
    {
        d_str_interp_context_free(context);

        return tmpl_err;
    }

    // perform the substitution via str_interp_alloc
    enum dj_str_interp_error interp_err = d_str_interp_alloc(context,
                                                             _format,
                                                             _result);

    d_str_interp_context_free(context);

    // translate interp errors
    if (interp_err != D_STR_INTERP_SUCCESS)
    {
        if (interp_err == D_STR_INTERP_ERROR_ALLOCATION_FAILED)
        {
            return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
        }

        return D_TEXT_TEMPLATE_ERROR_INTERP_FAILED;
    }

    return D_TEXT_TEMPLATE_SUCCESS;
}

/*
d_text_template_render_length
  A str_interp context made for the call and filled from the bindings, each key
wrapped in the markers and each nested or function binding rendered to its text;
then d_str_interp_length, its errors translated, and the context freed whatever
the result.
*/
enum dj_text_template_error
d_text_template_render_length(
    const struct dj_text_template* _template,
    const char*                    _format,
    size_t*                        _length
)
{
    // validate parameters
    if ( (!_template)  ||
         (!_format)    ||
         (!_length) )
    {
        return D_TEXT_TEMPLATE_ERROR_NULL_PARAM;
    }

    // create an interp context and populate from bindings
    struct dj_str_interp_context* context = d_str_interp_context_new();
    if (!context)
    {
        return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
    }

    // build the interp context with marker-wrapped keys
    enum dj_text_template_error tmpl_err =
        d_internal_template_build_interp_context(_template,
                                                 context,
                                                 0);
    if (tmpl_err != D_TEXT_TEMPLATE_SUCCESS)
    {
        d_str_interp_context_free(context);

        return tmpl_err;
    }

    // calculate length via str_interp_length
    enum dj_str_interp_error interp_err = d_str_interp_length(context,
                                                              _format,
                                                              _length);

    d_str_interp_context_free(context);

    // translate interp errors
    if (interp_err != D_STR_INTERP_SUCCESS)
    {
        return D_TEXT_TEMPLATE_ERROR_INTERP_FAILED;
    }

    return D_TEXT_TEMPLATE_SUCCESS;
}


//==============================================================================
// 12. KEY WRAPPING UTILITY
//==============================================================================

/**
 * @brief The longest bound key that the text starts with.
 *
 * @param[in]  _template  the template.
 * @param[in]  _text      the text, from the position being matched.
 * @param[in]  _length    how many bytes of it remain.
 * @param[out] _key_len   receives the key's length; 0 when none matches.
 * @return the key's binding index, or -1 when none matches.
 *
 * A walk over every binding, keeping the longest key that fits in what
 * remains and equals its start; a key no longer than the best so far is
 * not compared.
 */
static
int
d_internal_template_longest_key(
    const struct dj_text_template* _template,
    const char*                    _text,
    size_t                         _length,
    size_t*                        _key_len
)
{
    int best_index = -1;

    *_key_len = 0;

    for (size_t i = 0; i < _template->binding_count; i++)
    {
        if (_template->bindings[i].key_length > _length)
        {
            continue;
        }

        if (_template->bindings[i].key_length <= *_key_len)
        {
            continue;
        }

        if (d_strequals(_text,
                        _template->bindings[i].key_length,
                        _template->bindings[i].key,
                        _template->bindings[i].key_length))
        {
            best_index = (int)i;
            *_key_len  = _template->bindings[i].key_length;
        }
    }

    return best_index;
}

/*
d_text_template_wrap_keys
  Walks the input once: at each position the longest bound key there is
written between the markers, and any other byte as it is. Given "Hello name,
your age is age", keys "name" and "age", and markers "{{" and "}}", it
writes "Hello {{name}}, your age is {{age}}".
*/
enum dj_text_template_error
d_text_template_wrap_keys(
    const struct dj_text_template* _template,
    const char*                    _input,
    char*                          _buffer,
    size_t                         _buffer_size
)
{
    // validate parameters
    if ( (!_template)  ||
         (!_input)     ||
         (!_buffer) )
    {
        return D_TEXT_TEMPLATE_ERROR_NULL_PARAM;
    }

    // check buffer size
    if (_buffer_size == 0)
    {
        return D_TEXT_TEMPLATE_ERROR_BUFFER_TOO_SMALL;
    }

    // initialize
    size_t pos       = 0;
    size_t out_pos   = 0;
    size_t input_len = strlen(_input);

    size_t best_len;  // filled before it is read
    // process input string
    while (pos < input_len)
    {
        // find the longest matching key at this position
        int best_index = d_internal_template_longest_key(_template,
                                                         &_input[pos],
                                                         input_len - pos,
                                                         &best_len);

        // if a key matched, emit prefix + key + suffix
        if (best_index >= 0)
        {
            size_t wrapped_len = _template->marker.prefix_length
                               + best_len
                               + _template->marker.suffix_length;

            // check output space
            if (out_pos + wrapped_len >= _buffer_size)
            {
                return D_TEXT_TEMPLATE_ERROR_BUFFER_TOO_SMALL;
            }

            // emit prefix
            d_memcpy(&_buffer[out_pos],
                     _template->marker.prefix,
                     _template->marker.prefix_length);
            out_pos += _template->marker.prefix_length;

            // emit key
            d_memcpy(&_buffer[out_pos],
                     _template->bindings[best_index].key,
                     best_len);
            out_pos += best_len;

            // emit suffix
            d_memcpy(&_buffer[out_pos],
                     _template->marker.suffix,
                     _template->marker.suffix_length);
            out_pos += _template->marker.suffix_length;

            pos += best_len;

            continue;
        }

        // regular character
        if (out_pos + 1 >= _buffer_size)
        {
            return D_TEXT_TEMPLATE_ERROR_BUFFER_TOO_SMALL;
        }

        _buffer[out_pos++] = _input[pos++];
    }

    // null terminate
    _buffer[out_pos] = '\0';

    return D_TEXT_TEMPLATE_SUCCESS;
}

/*
d_text_template_wrap_keys_alloc
  Allocates for the worst case, every byte a key wrapped in both markers, and
fills it with d_text_template_wrap_keys; a failure frees it.
*/
enum dj_text_template_error
d_text_template_wrap_keys_alloc(
    const struct dj_text_template* _template,
    const char*                    _input,
    char**                         _result
)
{
    // validate parameters
    if ( (!_template)  ||
         (!_input)     ||
         (!_result) )
    {
        return D_TEXT_TEMPLATE_ERROR_NULL_PARAM;
    }

    // worst case: every character is part of a key, each key gets
    // prefix + suffix added; allocate conservatively
    size_t input_len     = strlen(_input);
    size_t max_expansion = _template->marker.prefix_length
                         + _template->marker.suffix_length;
    size_t buffer_size   = 0;

    // a size that wraps cannot be allocated
    if ( (d_ckd_mul(&buffer_size,
                    input_len,
                    max_expansion + 1)) ||
         (d_ckd_add(&buffer_size,
                    buffer_size,
                    1)) )
    {
        return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
    }

    char* buffer = malloc(buffer_size);
    if (!buffer)
    {
        return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
    }

    // perform wrapping
    enum dj_text_template_error err = d_text_template_wrap_keys(_template,
                                                                _input,
                                                                buffer,
                                                                buffer_size);

    // check for errors
    if (err != D_TEXT_TEMPLATE_SUCCESS)
    {
        free(buffer);

        return err;
    }

    *_result = buffer;

    return D_TEXT_TEMPLATE_SUCCESS;
}


//==============================================================================
// 13. UTILITY FUNCTIONS
//==============================================================================

/*
d_text_template_error_string
  A switch over the errors; any other value is "unknown error".
*/
const char*
d_text_template_error_string(
    enum dj_text_template_error _error
)
{
    switch (_error)
    {
        case D_TEXT_TEMPLATE_SUCCESS:
            return "success";

        case D_TEXT_TEMPLATE_ERROR_NULL_PARAM:
            return "null parameter";

        case D_TEXT_TEMPLATE_ERROR_BUFFER_TOO_SMALL:
            return "buffer too small";

        case D_TEXT_TEMPLATE_ERROR_KEY_NOT_FOUND:
            return "key not found";

        case D_TEXT_TEMPLATE_ERROR_NESTING_TOO_DEEP:
            return "nesting depth exceeded";

        case D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED:
            return "memory allocation failed";

        case D_TEXT_TEMPLATE_ERROR_INVALID_MARKER:
            return "invalid marker";

        case D_TEXT_TEMPLATE_ERROR_INTERP_FAILED:
            return "interpolation failed";

        case D_TEXT_TEMPLATE_ERROR_CYCLE_DETECTED:
            return "cycle detected in template bindings";

        case D_TEXT_TEMPLATE_ERROR_FUNCTION_FAILED:
            return "function binding callback failed";

        case D_TEXT_TEMPLATE_ERROR_LIST_CALLBACK_FAILED:
            return "list per-item callback failed";

        case D_TEXT_TEMPLATE_ERROR_LIST_ITEM_RENDER_FAILED:
            return "list item render failed";

        default:
            return "unknown error";
    }
}
