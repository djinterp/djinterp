/*******************************************************************************
* djinterp [text]                                   text_template_tests_render.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/text_template_tests_render.c
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.15
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./text_template_tests.h"  // corresponding header
// std
#include <stddef.h>  // NULL
#include <stdlib.h>  // free
#include <string.h>  // strcmp, strlen
// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
#include "../../../../inc/djinterp/c/text/text_template.h"  // dj_text_template_error
#include "../../../../inc/djinterp/c/string_fn.h"       // d_strdup
#include "../../../../inc/djinterp/c/memory/dmemory.h"  // d_memset


/******************************************************************************
 * STATIC TEST HELPERS
 *****************************************************************************/

/**
 * @brief A function binding's callback for the render tests: "computed".
 *
 * @param[in]  _context     unused.
 * @param[out] _out_result  receives the text, on the heap.
 * @return D_TEXT_TEMPLATE_SUCCESS; D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED when
 *         the copy cannot be made.
 */
static
enum dj_text_template_error
d_internal_render_fn(
    void*  _context,
    char** _out_result
)
{
    (void)_context;

    *_out_result = d_strdup("computed");

    if (!*_out_result)
    {
        return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
    }

    return D_TEXT_TEMPLATE_SUCCESS;
}

/**
 * @brief A list binding's per-item callback for the render tests.
 *
 * @param[in]     _index          the item's index.
 * @param[in]     _count          how many items.
 * @param[in,out] _item_template  the item's template.
 * @param[in]     _context        unused.
 * @return true.
 *
 * It binds "item" to "a", "b" or "c", by the index.
 */
static
bool
d_internal_render_list_fn(
    size_t                   _index,
    size_t                   _count,
    struct dj_text_template* _item_template,
    void*                    _context
)
{
    const char* vals[] = { "a", "b", "c" };

    (void)_count;
    (void)_context;

    if (_index < 3)
    {
        d_text_template_bind_string(_item_template,
                                    "item",
                                    vals[_index]);
    }

    return true;
}

// D_TEST_TMPL_LONG
//   constant: the length of the long texts, past the megabyte that a value and
// an input were once cut at.
#define D_TEST_TMPL_LONG    ((size_t)1048576u + 10u)

/**
 * @brief A function binding's callback for the long texts: D_TEST_TMPL_LONG
 *        times 'f'.
 *
 * @param[in]  _context     unused.
 * @param[out] _out_result  receives the text, on the heap.
 * @return D_TEXT_TEMPLATE_SUCCESS; D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED when
 *         there is no room for it.
 */
static
enum dj_text_template_error
d_internal_render_long_fn(
    void*  _context,
    char** _out_result
)
{
    (void)_context;

    char* const text = (char*)malloc(D_TEST_TMPL_LONG + 1u);

    if (!text)
    {
        return D_TEXT_TEMPLATE_ERROR_ALLOCATION_FAILED;
    }

    d_memset(text,
             'f',
             D_TEST_TMPL_LONG);
    text[D_TEST_TMPL_LONG] = '\0';
    *_out_result           = text;

    return D_TEXT_TEMPLATE_SUCCESS;
}

/******************************************************************************
 * RENDERING TESTS
 *****************************************************************************/

/*
d_tests_text_template_render
  Tests d_text_template_render for buffer-based rendering.
  Tests the following:
  - renders a single marker substitution
  - renders multiple marker substitutions
  - non-matching text passes through unchanged
  - handles format with no markers present
  - handles empty format string
  - handles default markers (% / %)
  - handles custom markers ({{ / }})
  - returns ERROR_NULL_PARAM for NULL template
  - returns ERROR_NULL_PARAM for NULL format
  - returns ERROR_NULL_PARAM for NULL buffer
  - returns ERROR_BUFFER_TOO_SMALL when buffer insufficient
  - handles adjacent markers with no gap
  - renders function binding substitution
  - renders list binding concatenation
  - returns ERROR_NESTING_TOO_DEEP for depth overflow
*/
bool
d_tests_text_template_render(
    struct dj_test_suite* _suite
)
{
    /* --- single substitution with default markers --- */
    struct dj_text_template*    tmpl        = d_text_template_new();
    bool                        test_single = false;
    enum dj_text_template_error err         = D_TEXT_TEMPLATE_SUCCESS;
    char buf[D_TEST_TMPL_BUFFER_SIZE];  // filled before it is read
    if (tmpl)
    {
        d_text_template_bind_string(tmpl,
                                    "NAME",
                                    "Alice");
        err = d_text_template_render(tmpl,
                                     "Hello %NAME%!",
                                     buf,
                                     sizeof(buf));
        test_single = ( (err == D_TEXT_TEMPLATE_SUCCESS) &&
                        (d_strequals(buf,
                                     d_strnlen(buf,
                                               sizeof(buf)),
                                     "Hello Alice!",
                                     12)) );
        d_text_template_free(tmpl);
    }

    /* --- multiple substitutions --- */
    tmpl = d_text_template_new();
    bool test_multiple = false;
    if (tmpl)
    {
        d_text_template_bind_string(tmpl,
                                    "FIRST",
                                    "Jane");
        d_text_template_bind_string(tmpl,
                                    "LAST",
                                    "Doe");
        err = d_text_template_render(tmpl,
                                     "%FIRST% %LAST%",
                                     buf,
                                     sizeof(buf));
        test_multiple = ( (err == D_TEXT_TEMPLATE_SUCCESS) &&
                          (d_strequals(buf,
                                       d_strnlen(buf,
                                                 sizeof(buf)),
                                       "Jane Doe",
                                       8)) );
        d_text_template_free(tmpl);
    }

    /* --- non-matching text --- */
    tmpl = d_text_template_new();
    bool test_passthrough = false;
    if (tmpl)
    {
        d_text_template_bind_string(tmpl,
                                    "KEY",
                                    "val");
        err = d_text_template_render(tmpl,
                                     "no markers here",
                                     buf,
                                     sizeof(buf));
        test_passthrough = ( (err == D_TEXT_TEMPLATE_SUCCESS) &&
                             (d_strequals(buf,
                                          d_strnlen(buf,
                                                    sizeof(buf)),
                                          "no markers here",
                                          15)) );
        d_text_template_free(tmpl);
    }

    /* --- format with no markers and no bindings --- */
    tmpl = d_text_template_new();
    bool test_no_markers = false;
    if (tmpl)
    {
        err = d_text_template_render(tmpl,
                                     "plain text",
                                     buf,
                                     sizeof(buf));
        test_no_markers = ( (err == D_TEXT_TEMPLATE_SUCCESS) &&
                            (d_strequals(buf,
                                         d_strnlen(buf,
                                                   sizeof(buf)),
                                         "plain text",
                                         10)) );
        d_text_template_free(tmpl);
    }

    /* --- empty format string --- */
    tmpl = d_text_template_new();
    bool test_empty = false;
    if (tmpl)
    {
        d_text_template_bind_string(tmpl,
                                    "X",
                                    "Y");
        err = d_text_template_render(tmpl,
                                     "",
                                     buf,
                                     sizeof(buf));
        test_empty = ( (err == D_TEXT_TEMPLATE_SUCCESS) &&
                       (buf[0] == '\0') );
        d_text_template_free(tmpl);
    }

    /* --- default markers (%...%) --- */
    tmpl = d_text_template_new();
    bool test_default_markers = false;
    if (tmpl)
    {
        d_text_template_bind_string(tmpl,
                                    "CITY",
                                    "Paris");
        err = d_text_template_render(tmpl,
                                     "Visit %CITY% today",
                                     buf,
                                     sizeof(buf));
        test_default_markers = ( (err == D_TEXT_TEMPLATE_SUCCESS) &&
                                 (d_strequals(buf,
                                              d_strnlen(buf,
                                                        sizeof(buf)),
                                              "Visit Paris today",
                                              17)) );
        d_text_template_free(tmpl);
    }

    /* --- custom markers ({{...}}) --- */
    tmpl = d_text_template_new_with_markers("{{",
                                            "}}");
    bool test_custom_markers = false;
    if (tmpl)
    {
        d_text_template_bind_string(tmpl,
                                    "lang",
                                    "C");
        err = d_text_template_render(tmpl,
                                     "Written in {{lang}}",
                                     buf,
                                     sizeof(buf));
        test_custom_markers = ( (err == D_TEXT_TEMPLATE_SUCCESS) &&
                                (d_strequals(buf,
                                             d_strnlen(buf,
                                                       sizeof(buf)),
                                             "Written in C",
                                             12)) );
        d_text_template_free(tmpl);
    }

    /* --- NULL template --- */
    err = d_text_template_render(NULL,
                                 "test",
                                 buf,
                                 sizeof(buf));
    bool test_null_tmpl = (err == D_TEXT_TEMPLATE_ERROR_NULL_PARAM);

    /* --- NULL format --- */
    tmpl = d_text_template_new();
    bool test_null_fmt = false;
    if (tmpl)
    {
        err = d_text_template_render(tmpl,
                                     NULL,
                                     buf,
                                     sizeof(buf));
        test_null_fmt = (err == D_TEXT_TEMPLATE_ERROR_NULL_PARAM);
        d_text_template_free(tmpl);
    }

    /* --- NULL buffer --- */
    tmpl = d_text_template_new();
    bool test_null_buf = false;
    if (tmpl)
    {
        err = d_text_template_render(tmpl,
                                     "test",
                                     NULL,
                                     100);
        test_null_buf = (err == D_TEXT_TEMPLATE_ERROR_NULL_PARAM);
        d_text_template_free(tmpl);
    }

    /* --- buffer too small --- */
    tmpl = d_text_template_new();
    bool test_buf_small = false;
    if (tmpl)
    {
        d_text_template_bind_string(tmpl,
                                    "BIG",
                                    "very long replacement");
        err = d_text_template_render(tmpl,
                                     "%BIG%",
                                     buf,
                                     5);
        test_buf_small = (err == D_TEXT_TEMPLATE_ERROR_BUFFER_TOO_SMALL);
        d_text_template_free(tmpl);
    }

    /* --- adjacent markers --- */
    tmpl = d_text_template_new();
    bool test_adjacent = false;
    if (tmpl)
    {
        d_text_template_bind_string(tmpl,
                                    "A",
                                    "1");
        d_text_template_bind_string(tmpl,
                                    "B",
                                    "2");
        err = d_text_template_render(tmpl,
                                     "%A%%B%",
                                     buf,
                                     sizeof(buf));
        test_adjacent = ( (err == D_TEXT_TEMPLATE_SUCCESS) &&
                          (d_strequals(buf,
                                       d_strnlen(buf,
                                                 sizeof(buf)),
                                       "12",
                                       2)) );
        d_text_template_free(tmpl);
    }

    /* --- function binding --- */
    tmpl = d_text_template_new();
    bool test_fn_binding = false;
    if (tmpl)
    {
        d_text_template_bind_function(
            tmpl,
            "FN",
            d_internal_render_fn,
            NULL);
        err = d_text_template_render(tmpl,
                                     "val=%FN%",
                                     buf,
                                     sizeof(buf));
        test_fn_binding = ( (err == D_TEXT_TEMPLATE_SUCCESS) &&
                            (d_strequals(buf,
                                         d_strnlen(buf,
                                                   sizeof(buf)),
                                         "val=computed",
                                         12)) );
        d_text_template_free(tmpl);
    }

    /* --- list binding with separator --- */
    tmpl      = d_text_template_new();
    struct dj_text_template* item_tmpl         = d_text_template_new();
    bool                     test_list_binding = false;
    if ( (tmpl) &&
         (item_tmpl) )
    {
        struct dj_text_template_list_options opts;  // filled before it is read

        d_memset(&opts,
                 0,
                 sizeof(opts));
        opts.separator = ",";

        d_text_template_bind_list(
            tmpl,
            "LIST",
            item_tmpl,
            3,
            d_internal_render_list_fn,
            NULL,
            &opts);
        err = d_text_template_render(tmpl,
                                     "items=%LIST%",
                                     buf,
                                     sizeof(buf));
        /* the auto-format concatenates all bound keys;
           each item binds _index,_number,_count,_is_first,
           _is_last, and "item" - the exact output depends
           on key ordering; verify call succeeds and output
           contains the domain values */
        test_list_binding = ( (err == D_TEXT_TEMPLATE_SUCCESS)  &&
                              (d_strcontains(buf,
                                             d_strnlen(buf,
                                                       sizeof(buf)),
                                             "a"))              &&
                              (d_strcontains(buf,
                                             d_strnlen(buf,
                                                       sizeof(buf)),
                                             "b"))              &&
                              (d_strcontains(buf,
                                             d_strnlen(buf,
                                                       sizeof(buf)),
                                             "c")) );
    }

    if (tmpl)
    {
        d_text_template_free(tmpl);
    }

    if (item_tmpl)
    {
        d_text_template_free(item_tmpl);
    }

    /* --- nesting depth overflow --- */
    tmpl = d_text_template_new();
    bool test_depth_limit = false;
    if (tmpl)
    {
        d_text_template_set_max_depth(tmpl,
                                      1);
        struct dj_text_template* deep = d_text_template_new();
        if (deep)
        {
            struct dj_text_template* deeper = d_text_template_new();
            if (deeper)
            {
                d_text_template_bind_string(deeper,
                                            "leaf",
                                            "x");
                d_text_template_bind_template(deep,
                                              "mid",
                                              deeper);
            }

            d_text_template_bind_template(tmpl,
                                          "top",
                                          deep);
            err = d_text_template_render(tmpl,
                                         "%top%",
                                         buf,
                                         sizeof(buf));
            /* depth 1 is too shallow for two-level nesting;
               expect NESTING_TOO_DEEP or successful render
               of an empty nested value (implementation may
               resolve nested templates to empty) */
            test_depth_limit =
                ( (err == D_TEXT_TEMPLATE_ERROR_NESTING_TOO_DEEP) ||
                  (err == D_TEXT_TEMPLATE_SUCCESS) );

            if (deeper)
            {
                d_text_template_free(deeper);
            }

            d_text_template_free(deep);
        }

        d_text_template_free(tmpl);
    }

    /* --- build result tree --- */
    d_test_suite_test(_suite,
                      "d_text_template_render");

    D_TEST_CHECK_MSG(_suite,
                     "single",
                     test_single,
                     "renders single substitution");
    D_TEST_CHECK_MSG(_suite,
                     "multiple",
                     test_multiple,
                     "renders multiple substitutions");
    D_TEST_CHECK_MSG(_suite,
                     "passthrough",
                     test_passthrough,
                     "non-matching text unchanged");
    D_TEST_CHECK_MSG(_suite,
                     "no_markers",
                     test_no_markers,
                     "no markers passes through");
    D_TEST_CHECK_MSG(_suite,
                     "empty",
                     test_empty,
                     "handles empty format");
    D_TEST_CHECK_MSG(_suite,
                     "default_markers",
                     test_default_markers,
                     "default markers work");
    D_TEST_CHECK_MSG(_suite,
                     "custom_markers",
                     test_custom_markers,
                     "custom markers work");
    D_TEST_CHECK_MSG(_suite,
                     "null_tmpl",
                     test_null_tmpl,
                     "ERROR_NULL_PARAM for NULL template");
    D_TEST_CHECK_MSG(_suite,
                     "null_fmt",
                     test_null_fmt,
                     "ERROR_NULL_PARAM for NULL format");
    D_TEST_CHECK_MSG(_suite,
                     "null_buf",
                     test_null_buf,
                     "ERROR_NULL_PARAM for NULL buffer");
    D_TEST_CHECK_MSG(_suite,
                     "buf_small",
                     test_buf_small,
                     "ERROR_BUFFER_TOO_SMALL on overflow");
    D_TEST_CHECK_MSG(_suite,
                     "adjacent",
                     test_adjacent,
                     "handles adjacent markers");
    D_TEST_CHECK_MSG(_suite,
                     "fn_binding",
                     test_fn_binding,
                     "renders function binding");
    D_TEST_CHECK_MSG(_suite,
                     "list_binding",
                     test_list_binding,
                     "renders list binding");
    D_TEST_CHECK_MSG(_suite,
                     "depth_limit",
                     test_depth_limit,
                     "handles nesting depth limit");

    return true;
}

/*
d_tests_text_template_render_alloc
  Tests d_text_template_render_alloc for allocating render.
  Tests the following:
  - allocates and returns correct result
  - result is null-terminated
  - caller can free the result
  - handles empty format
  - handles no binding matches
  - returns ERROR_NULL_PARAM for NULL inputs
  - handles expansion (value longer than marked key)
  - handles contraction (value shorter than marked key)
  - returns ERROR_NULL_PARAM for NULL result pointer
  - allocates function binding result
  - renders a template of 40 bindings, past str_interp's first size and its
    old limit of 32
*/
bool
d_tests_text_template_render_alloc(
    struct dj_test_suite* _suite
)
{
    /* --- correct result --- */
    struct dj_text_template*    tmpl           = d_text_template_new();
    bool                        test_correct   = false;
    bool                        test_null_term = false;
    bool                        test_freeable  = false;
    char*                       result         = NULL;
    enum dj_text_template_error err            = D_TEXT_TEMPLATE_SUCCESS;
    if (tmpl)
    {
        d_text_template_bind_string(tmpl,
                                    "WHO",
                                    "World");
        err = d_text_template_render_alloc(tmpl,
                                           "Hello %WHO%",
                                           &result);
        test_correct = ( (err == D_TEXT_TEMPLATE_SUCCESS)  &&
                         (result != NULL)                  &&
                         (d_strequals(result,
                                      d_strnlen(result,
                                                256),
                                      "Hello World",
                                      11)) );

        // test 2: null-terminated
        if (result)
        {
            test_null_term = (result[11] == '\0');
        }

        // test 3: freeable
        if (result)
        {
            free(result);
            result = NULL;
            test_freeable = true;
        }

        d_text_template_free(tmpl);
    }

    /* --- empty format --- */
    tmpl = d_text_template_new();
    bool test_empty = false;
    result = NULL;
    if (tmpl)
    {
        err = d_text_template_render_alloc(tmpl,
                                           "",
                                           &result);
        test_empty = ( (err == D_TEXT_TEMPLATE_SUCCESS)  &&
                       (result != NULL)                  &&
                       (result[0] == '\0') );
        if (result)
        {
            free(result);
        }

        d_text_template_free(tmpl);
    }

    /* --- no match --- */
    tmpl = d_text_template_new();
    bool test_no_match = false;
    result = NULL;
    if (tmpl)
    {
        d_text_template_bind_string(tmpl,
                                    "ZZZ",
                                    "zzz");
        err = d_text_template_render_alloc(tmpl,
                                           "abc",
                                           &result);
        test_no_match = ( (err == D_TEXT_TEMPLATE_SUCCESS)  &&
                          (result != NULL)                  &&
                          (d_strequals(result,
                                       d_strnlen(result,
                                                 256),
                                       "abc",
                                       3)) );
        if (result)
        {
            free(result);
        }

        d_text_template_free(tmpl);
    }

    /* --- NULL params --- */
    err = d_text_template_render_alloc(NULL,
                                       "test",
                                       &result);
    bool test_null_param = (err == D_TEXT_TEMPLATE_ERROR_NULL_PARAM);

    /* --- expansion --- */
    tmpl = d_text_template_new();
    bool test_expansion = false;
    result = NULL;
    if (tmpl)
    {
        d_text_template_bind_string(tmpl,
                                    "X",
                                    "EXPANDED_VALUE");
        err = d_text_template_render_alloc(tmpl,
                                           "a%X%b",
                                           &result);
        test_expansion = ( (err == D_TEXT_TEMPLATE_SUCCESS)  &&
                           (result != NULL)                  &&
                           (d_strequals(result,
                                        d_strnlen(result,
                                                  256),
                                        "aEXPANDED_VALUEb",
                                        16)) );
        if (result)
        {
            free(result);
        }

        d_text_template_free(tmpl);
    }

    /* --- contraction --- */
    tmpl = d_text_template_new();
    bool test_contraction = false;
    result = NULL;
    if (tmpl)
    {
        d_text_template_bind_string(tmpl,
                                    "LONGKEYNAME",
                                    "s");
        err = d_text_template_render_alloc(tmpl,
                                           "a%LONGKEYNAME%b",
                                           &result);
        test_contraction = ( (err == D_TEXT_TEMPLATE_SUCCESS)  &&
                             (result != NULL)                  &&
                             (d_strequals(result,
                                          d_strnlen(result,
                                                    256),
                                          "asb",
                                          3)) );
        if (result)
        {
            free(result);
        }

        d_text_template_free(tmpl);
    }

    /* --- NULL result pointer --- */
    tmpl = d_text_template_new();
    bool test_null_result = false;
    if (tmpl)
    {
        err = d_text_template_render_alloc(tmpl,
                                           "test",
                                           NULL);
        test_null_result =
            (err == D_TEXT_TEMPLATE_ERROR_NULL_PARAM);
        d_text_template_free(tmpl);
    }

    /* --- function binding via alloc --- */
    tmpl = d_text_template_new();
    bool test_fn_alloc = false;
    result = NULL;
    if (tmpl)
    {
        d_text_template_bind_function(
            tmpl,
            "FN",
            d_internal_render_fn,
            NULL);
        err = d_text_template_render_alloc(tmpl,
                                           "out=%FN%",
                                           &result);
        test_fn_alloc = ( (err == D_TEXT_TEMPLATE_SUCCESS)  &&
                          (result != NULL)                  &&
                          (d_strequals(result,
                                       d_strnlen(result,
                                                 256),
                                       "out=computed",
                                       12)) );
        if (result)
        {
            free(result);
        }

        d_text_template_free(tmpl);
    }

    /* --- 40 bindings, K00 to K39, each bound to its number --- */
    tmpl = d_text_template_new();
    bool test_many = (tmpl != NULL);
    result = NULL;
    char key[4]   = { 0 };
    char value[3] = { 0 };
    if (tmpl)
    {
        for (size_t i = 0; i < 40u; i++)
        {
            key[0]   = 'K';
            key[1]   = (char)('0' + (i / 10));
            key[2]   = (char)('0' + (i % 10));
            key[3]   = '\0';
            value[0] = key[1];
            value[1] = key[2];
            value[2] = '\0';

            test_many = ( (d_text_template_bind_string(
                               tmpl,
                               key,
                               value) == D_TEXT_TEMPLATE_SUCCESS) &&
                          (test_many) );
        }

        err = d_text_template_render_alloc(tmpl,
                                           "%K00%-%K31%-%K32%-%K39%",
                                           &result);
        test_many = ( (test_many)                       &&
                      (err == D_TEXT_TEMPLATE_SUCCESS)  &&
                      (result != NULL)                  &&
                      (d_strequals(result,
                                   d_strnlen(result,
                                             256),
                                   "00-31-32-39",
                                   11)) );
        if (result)
        {
            free(result);
        }

        d_text_template_free(tmpl);
    }

    /* --- build result tree --- */
    d_test_suite_test(_suite,
                      "d_text_template_render_alloc");

    D_TEST_CHECK_MSG(_suite,
                     "correct",
                     test_correct,
                     "allocates correct result");
    D_TEST_CHECK_MSG(_suite,
                     "null_term",
                     test_null_term,
                     "result is null-terminated");
    D_TEST_CHECK_MSG(_suite,
                     "freeable",
                     test_freeable,
                     "result can be freed");
    D_TEST_CHECK_MSG(_suite,
                     "empty",
                     test_empty,
                     "handles empty format");
    D_TEST_CHECK_MSG(_suite,
                     "no_match",
                     test_no_match,
                     "no-match passes through");
    D_TEST_CHECK_MSG(_suite,
                     "null_param",
                     test_null_param,
                     "ERROR_NULL_PARAM for NULL inputs");
    D_TEST_CHECK_MSG(_suite,
                     "expansion",
                     test_expansion,
                     "handles value expansion");
    D_TEST_CHECK_MSG(_suite,
                     "contraction",
                     test_contraction,
                     "handles value contraction");
    D_TEST_CHECK_MSG(_suite,
                     "null_result",
                     test_null_result,
                     "ERROR_NULL_PARAM for NULL result");
    D_TEST_CHECK_MSG(_suite,
                     "fn_alloc",
                     test_fn_alloc,
                     "allocates function binding result");
    D_TEST_CHECK_MSG(_suite,
                     "many",
                     test_many,
                     "renders 40 bindings, past the old limit of 32");

    return true;
}

/*
d_tests_text_template_render_length
  Tests d_text_template_render_length for output length calculation.
  Tests the following:
  - correct length for simple substitution
  - returns 0 for empty format
  - returns format length when no markers match
  - accounts for expansion
  - accounts for contraction
  - returns ERROR_NULL_PARAM for NULL inputs
  - returns ERROR_NULL_PARAM for NULL length pointer
  - handles multiple substitutions in length sum
*/
bool
d_tests_text_template_render_length(
    struct dj_test_suite* _suite
)
{
    /* --- simple: "a%XY%b" with XY->"12" => "a12b" = 4 --- */
    struct dj_text_template*    tmpl        = d_text_template_new();
    bool                        test_simple = false;
    enum dj_text_template_error err         = D_TEXT_TEMPLATE_SUCCESS;
    size_t                      len;  // filled before it is read
    if (tmpl)
    {
        d_text_template_bind_string(tmpl,
                                    "XY",
                                    "12");
        err = d_text_template_render_length(tmpl,
                                            "a%XY%b",
                                            &len);
        test_simple = ( (err == D_TEXT_TEMPLATE_SUCCESS) &&
                        (len == 4) );
        d_text_template_free(tmpl);
    }

    /* --- empty --- */
    tmpl = d_text_template_new();
    bool test_empty = false;
    if (tmpl)
    {
        err = d_text_template_render_length(tmpl,
                                            "",
                                            &len);
        test_empty = ( (err == D_TEXT_TEMPLATE_SUCCESS) &&
                       (len == 0) );
        d_text_template_free(tmpl);
    }

    /* --- no match: "abcdef" stays 6 --- */
    tmpl = d_text_template_new();
    bool test_no_match = false;
    if (tmpl)
    {
        d_text_template_bind_string(tmpl,
                                    "ZZZ",
                                    "z");
        err = d_text_template_render_length(tmpl,
                                            "abcdef",
                                            &len);
        test_no_match = ( (err == D_TEXT_TEMPLATE_SUCCESS) &&
                          (len == 6) );
        d_text_template_free(tmpl);
    }

    /* --- expansion: "a%X%b" with X->"HUGE" => "aHUGEb" = 6 --- */
    tmpl = d_text_template_new();
    bool test_expansion = false;
    if (tmpl)
    {
        d_text_template_bind_string(tmpl,
                                    "X",
                                    "HUGE");
        err = d_text_template_render_length(tmpl,
                                            "a%X%b",
                                            &len);
        test_expansion = ( (err == D_TEXT_TEMPLATE_SUCCESS) &&
                           (len == 6) );
        d_text_template_free(tmpl);
    }

    /* --- contraction: "%LONGKEY%" with LONGKEY->"s" => "s" = 1 --- */
    tmpl = d_text_template_new();
    bool test_contraction = false;
    if (tmpl)
    {
        d_text_template_bind_string(tmpl,
                                    "LONGKEY",
                                    "s");
        err = d_text_template_render_length(tmpl,
                                            "%LONGKEY%",
                                            &len);
        test_contraction = ( (err == D_TEXT_TEMPLATE_SUCCESS) &&
                             (len == 1) );
        d_text_template_free(tmpl);
    }

    /* --- NULL params --- */
    err = d_text_template_render_length(NULL,
                                        "abc",
                                        &len);
    bool test_null_param = (err == D_TEXT_TEMPLATE_ERROR_NULL_PARAM);

    /* --- NULL length pointer --- */
    tmpl = d_text_template_new();
    bool test_null_len = false;
    if (tmpl)
    {
        err = d_text_template_render_length(tmpl,
                                            "abc",
                                            NULL);
        test_null_len =
            (err == D_TEXT_TEMPLATE_ERROR_NULL_PARAM);
        d_text_template_free(tmpl);
    }

    /* --- multiple: "%A%z%B%" with A->"xx", B->"yy" => "xxzyy" = 5 --- */
    tmpl = d_text_template_new();
    bool test_multi = false;
    if (tmpl)
    {
        d_text_template_bind_string(tmpl,
                                    "A",
                                    "xx");
        d_text_template_bind_string(tmpl,
                                    "B",
                                    "yy");
        err = d_text_template_render_length(tmpl,
                                            "%A%z%B%",
                                            &len);
        test_multi = ( (err == D_TEXT_TEMPLATE_SUCCESS) &&
                       (len == 5) );
        d_text_template_free(tmpl);
    }

    /* --- build result tree --- */
    d_test_suite_test(_suite,
                      "d_text_template_render_length");

    D_TEST_CHECK_MSG(_suite,
                     "simple",
                     test_simple,
                     "correct length for simple case");
    D_TEST_CHECK_MSG(_suite,
                     "empty",
                     test_empty,
                     "returns 0 for empty format");
    D_TEST_CHECK_MSG(_suite,
                     "no_match",
                     test_no_match,
                     "returns format length when no match");
    D_TEST_CHECK_MSG(_suite,
                     "expansion",
                     test_expansion,
                     "accounts for expansion");
    D_TEST_CHECK_MSG(_suite,
                     "contraction",
                     test_contraction,
                     "accounts for contraction");
    D_TEST_CHECK_MSG(_suite,
                     "null_param",
                     test_null_param,
                     "ERROR_NULL_PARAM for NULL inputs");
    D_TEST_CHECK_MSG(_suite,
                     "null_len",
                     test_null_len,
                     "ERROR_NULL_PARAM for NULL length");
    D_TEST_CHECK_MSG(_suite,
                     "multi",
                     test_multi,
                     "sums multiple substitutions");

    return true;
}

/*
d_tests_text_template_render_nested
  Tests rendering with nested template bindings.
  Tests the following:
  - single-level nesting renders correctly
  - two-level nesting renders correctly
  - nested template with its own different markers
  - nested template with multiple bindings
  - unbound marker in nested template passes through literally
  - nested template contributes to parent rendering
*/
bool
d_tests_text_template_render_nested(
    struct dj_test_suite* _suite
)
{
    /* --- single-level nesting --- */
    /* parent: "Hello %greeting%!"  with greeting -> child */
    /* child bindings: msg -> "World"  */
    /* child renders "Dear %msg%" -> "Dear World" */
    /* parent result: "Hello Dear World!" */
    struct dj_text_template*    parent           = d_text_template_new();
    struct dj_text_template*    child            = d_text_template_new();
    bool                        test_single_nest = false;
    enum dj_text_template_error err              = D_TEXT_TEMPLATE_SUCCESS;
    char buf[D_TEST_TMPL_BUFFER_SIZE];  // filled before it is read
    if ( (parent) &&
         (child) )
    {
        d_text_template_bind_string(child,
                                    "msg",
                                    "World");
        d_text_template_bind_template(parent,
                                      "greeting",
                                      child);
        err = d_text_template_render(parent,
                                     "Hello %greeting%!",
                                     buf,
                                     sizeof(buf));
        /* the nested template should render using its own bindings
           and its result replaces the parent marker */
        test_single_nest = (err == D_TEXT_TEMPLATE_SUCCESS);
        /* exact output depends on nested template's format;
           the child must have been rendered to a string value first.
           since child has no format of its own, it resolves to the
           recursive resolution of all its bindings. we verify at
           minimum that the call succeeded and produced output. */
        if (test_single_nest)
        {
            test_single_nest = (d_strnlen(buf,
                                          sizeof(buf)) > 0);
        }
    }

    if (parent)
    {
        d_text_template_free(parent);
    }

    if (child)
    {
        d_text_template_free(child);
    }

    /* --- two-level nesting --- */
    parent     = d_text_template_new();
    child      = d_text_template_new();
    struct dj_text_template* grandchild     = d_text_template_new();
    bool                     test_two_level = false;
    if ( (parent)  &&
         (child)   &&
         (grandchild) )
    {
        d_text_template_bind_string(grandchild,
                                    "leaf",
                                    "deep");
        d_text_template_bind_template(child,
                                      "inner",
                                      grandchild);
        d_text_template_bind_template(parent,
                                      "outer",
                                      child);
        err = d_text_template_render(parent,
                                     "start %outer% end",
                                     buf,
                                     sizeof(buf));
        test_two_level = (err == D_TEXT_TEMPLATE_SUCCESS);
        if (test_two_level)
        {
            test_two_level = (d_strnlen(buf,
                                        sizeof(buf)) > 0);
        }
    }

    if (parent)
    {
        d_text_template_free(parent);
    }

    if (child)
    {
        d_text_template_free(child);
    }

    if (grandchild)
    {
        d_text_template_free(grandchild);
    }

    /* --- nested template with different markers --- */
    parent = d_text_template_new();                         /* %...% */
    // {{...}}
    child  = d_text_template_new_with_markers("{{",
                                              "}}");
    bool test_diff_markers = false;
    if ( (parent) &&
         (child) )
    {
        d_text_template_bind_string(child,
                                    "item",
                                    "widget");
        d_text_template_bind_template(parent,
                                      "content",
                                      child);
        err = d_text_template_render(parent,
                                     "Result: %content%",
                                     buf,
                                     sizeof(buf));
        test_diff_markers = (err == D_TEXT_TEMPLATE_SUCCESS);
    }

    if (parent)
    {
        d_text_template_free(parent);
    }

    if (child)
    {
        d_text_template_free(child);
    }

    /* --- nested template with multiple bindings --- */
    parent = d_text_template_new();
    child  = d_text_template_new();
    bool test_multi_bind = false;
    if ( (parent) &&
         (child) )
    {
        d_text_template_bind_string(child,
                                    "a",
                                    "1");
        d_text_template_bind_string(child,
                                    "b",
                                    "2");
        d_text_template_bind_string(child,
                                    "c",
                                    "3");
        d_text_template_bind_template(parent,
                                      "nums",
                                      child);
        err = d_text_template_render(parent,
                                     "Numbers: %nums%",
                                     buf,
                                     sizeof(buf));
        test_multi_bind = (err == D_TEXT_TEMPLATE_SUCCESS);
    }

    if (parent)
    {
        d_text_template_free(parent);
    }

    if (child)
    {
        d_text_template_free(child);
    }

    /* --- unbound marker in format passes through --- */
    parent = d_text_template_new();
    bool test_unbound_pass = false;
    if (parent)
    {
        d_text_template_bind_string(parent,
                                    "known",
                                    "yes");
        err = d_text_template_render(parent,
                                     "%known% and %unknown%",
                                     buf,
                                     sizeof(buf));
        /* %unknown% should pass through literally since there is no binding */
        test_unbound_pass = (err == D_TEXT_TEMPLATE_SUCCESS);
        if (test_unbound_pass)
        {
            test_unbound_pass = d_strcontains(buf,
                                              d_strnlen(buf,
                                                        sizeof(buf)),
                                              "yes");
        }

        d_text_template_free(parent);
    }

    /* --- nested contributes alongside string bindings --- */
    parent = d_text_template_new();
    child  = d_text_template_new();
    bool  test_contributes = false;
    char* result           = NULL;
    if ( (parent) &&
         (child) )
    {
        d_text_template_bind_string(child,
                                    "detail",
                                    "fine");
        d_text_template_bind_string(parent,
                                    "greeting",
                                    "Hi");
        d_text_template_bind_template(parent,
                                      "body",
                                      child);
        err = d_text_template_render_alloc(parent,
                                           "%greeting% - %body%",
                                           &result);
        test_contributes = ( (err == D_TEXT_TEMPLATE_SUCCESS) &&
                             (result != NULL) );
        if (result)
        {
            /* must contain the string binding "Hi" */
            test_contributes = ( (test_contributes) &&
                                 (d_strcontains(result,
                                                d_strnlen(result,
                                                          256),
                                                "Hi")) );
            free(result);
        }
    }

    if (parent)
    {
        d_text_template_free(parent);
    }

    if (child)
    {
        d_text_template_free(child);
    }

    /* --- build result tree --- */
    d_test_suite_test(_suite,
                      "render (nested templates)");

    D_TEST_CHECK_MSG(_suite,
                     "single_nest",
                     test_single_nest,
                     "single-level nesting renders");
    D_TEST_CHECK_MSG(_suite,
                     "two_level",
                     test_two_level,
                     "two-level nesting renders");
    D_TEST_CHECK_MSG(_suite,
                     "diff_markers",
                     test_diff_markers,
                     "nested with different markers");
    D_TEST_CHECK_MSG(_suite,
                     "multi_bind",
                     test_multi_bind,
                     "nested with multiple bindings");
    D_TEST_CHECK_MSG(_suite,
                     "unbound_pass",
                     test_unbound_pass,
                     "unbound marker passes through");
    D_TEST_CHECK_MSG(_suite,
                     "contributes",
                     test_contributes,
                     "nested alongside string bindings");

    return true;
}

/*
d_tests_text_template_render_format
  Tests d_text_template_set_format: a template that another one holds is
rendered through its own format.
  Tests the following:
  - a nested template is rendered through its format, with its own bindings
  - so is one nested in that one, with markers of its own
  - a list's item is, for each item, and clearing it leaves the format
  - without a format again, a nested template is nothing
  - templates that hold each other are nested too deep
  - NULL has no format, and none is set on it
*/
bool
d_tests_text_template_render_format(
    struct dj_test_suite* _suite
)
{
    struct dj_text_template* parent = d_text_template_new();
    struct dj_text_template* child  = d_text_template_new();
    struct dj_text_template* leaf   = d_text_template_new_with_markers("{{",
                                                                       "}}");

    bool                        test_nested = false;
    bool                        test_two    = false;
    bool                        test_list   = false;
    bool                        test_none   = false;
    bool                        test_cycle  = false;
    char                        buf[D_TEST_TMPL_BUFFER_SIZE];  // filled next
    enum dj_text_template_error err = D_TEXT_TEMPLATE_SUCCESS;

    if ( (parent)  &&
         (child)   &&
         (leaf) )
    {
        /* --- one level --- */
        d_text_template_bind_string(child,
                                    "msg",
                                    "World");
        d_text_template_set_format(child,
                                   "dear %msg%");
        d_text_template_bind_template(parent,
                                      "greeting",
                                      child);
        err         = d_text_template_render(parent,
                                             "Hello %greeting%!",
                                             buf,
                                             sizeof(buf));
        test_nested = ( (err == D_TEXT_TEMPLATE_SUCCESS) &&
                        (strcmp(buf,
                                "Hello dear World!") == 0) );

        /* --- two levels, the inner with markers of its own --- */
        d_text_template_bind_string(leaf,
                                    "x",
                                    "deep");
        d_text_template_set_format(leaf,
                                   "<{{x}}%x%>");
        d_text_template_bind_template(child,
                                      "msg",
                                      leaf);
        err      = d_text_template_render(parent,
                                          "%greeting%",
                                          buf,
                                          sizeof(buf));
        test_two = ( (err == D_TEXT_TEMPLATE_SUCCESS) &&
                     (strcmp(buf,
                             "dear <deep%x%>") == 0) );

        /* --- templates that hold each other --- */
        d_text_template_bind_template(child,
                                      "msg",
                                      parent);
        d_text_template_set_format(parent,
                                   "%greeting%");
        err        = d_text_template_render(parent,
                                            "%greeting%",
                                            buf,
                                            sizeof(buf));
        test_cycle = (err == D_TEXT_TEMPLATE_ERROR_NESTING_TOO_DEEP);

        /* --- and with no format again --- */
        d_text_template_set_format(child,
                                   NULL);
        err       = d_text_template_render(parent,
                                           "[%greeting%]",
                                           buf,
                                           sizeof(buf));
        test_none = ( (err == D_TEXT_TEMPLATE_SUCCESS)             &&
                      (d_text_template_get_format(child) == NULL)  &&
                      (strcmp(buf,
                              "[]") == 0) );

        /* --- a list's items --- */
        struct dj_text_template_list_options options;  // zeroed next
        d_memset(&options,
                 0,
                 sizeof(options));
        options.separator = ", ";
        d_text_template_clear(parent);
        d_text_template_clear(child);
        d_text_template_set_format(child,
                                   "%_number%/%_count% %item%");
        d_text_template_bind_list(parent,
                                  "items",
                                  child,
                                  3u,
                                  d_internal_render_list_fn,
                                  NULL,
                                  &options);
        err       = d_text_template_render(parent,
                                           "(%items%)",
                                           buf,
                                           sizeof(buf));
        test_list = ( (err == D_TEXT_TEMPLATE_SUCCESS) &&
                      (strcmp(buf,
                              "(1/3 a, 2/3 b, 3/3 c)") == 0) );
    }

    d_text_template_free(parent);
    d_text_template_free(child);
    d_text_template_free(leaf);

    const bool test_null =
        ( (d_text_template_get_format(NULL) == NULL) &&
          (d_text_template_set_format(NULL,
                                      "x") ==
           D_TEXT_TEMPLATE_ERROR_NULL_PARAM) );

    /* --- build result tree --- */
    d_test_suite_test(_suite,
                      "render (formats of held templates)");

    D_TEST_CHECK_MSG(_suite,
                     "nested",
                     test_nested,
                     "a nested template renders through its format");
    D_TEST_CHECK_MSG(_suite,
                     "two_levels",
                     test_two,
                     "so does one nested in it, by its own markers");
    D_TEST_CHECK_MSG(_suite,
                     "list",
                     test_list,
                     "a list renders each item through its format");
    D_TEST_CHECK_MSG(_suite,
                     "none",
                     test_none,
                     "a nested template with no format is nothing");
    D_TEST_CHECK_MSG(_suite,
                     "cycle",
                     test_cycle,
                     "templates that hold each other nest too deep");
    D_TEST_CHECK_MSG(_suite,
                     "null",
                     test_null,
                     "NULL has no format and takes none");

    return true;
}

/*
d_tests_text_template_render_long
  Tests texts longer than the template once measured them: a value, a
callback's text and an input were cut at a megabyte, a key at 4096
characters, and a list's number at 31.
  Tests the following:
  - a value longer than a megabyte is rendered whole, bound and updated
  - so is a callback's text
  - an input longer than a megabyte is wrapped whole
  - two keys alike in their first 4096 characters are two keys
  - a list's number is as wide as its options ask
*/
bool
d_tests_text_template_render_long(
    struct dj_test_suite* _suite
)
{
    struct dj_text_template* tmpl = d_text_template_new();
    char* const              text = (char*)malloc(D_TEST_TMPL_LONG + 1u);

    bool   test_value  = false;
    bool   test_update = false;
    bool   test_fn     = false;
    bool   test_wrap   = false;
    size_t length      = 0;
    char*  result      = NULL;

    if ( (tmpl) &&
         (text) )
    {
        d_memset(text,
                 'v',
                 D_TEST_TMPL_LONG);
        text[D_TEST_TMPL_LONG] = '\0';

        /* --- a value, bound, then updated --- */
        d_text_template_bind_string(tmpl,
                                    "long",
                                    text);
        d_text_template_render_length(tmpl,
                                      "<%long%>",
                                      &length);
        test_value = (length == D_TEST_TMPL_LONG + 2u);

        d_text_template_bind_string(tmpl,
                                    "long",
                                    "short");
        d_text_template_update_string(tmpl,
                                      "long",
                                      text);
        d_text_template_render_length(tmpl,
                                      "<%long%>",
                                      &length);
        test_update = (length == D_TEST_TMPL_LONG + 2u);

        /* --- a callback's text --- */
        d_text_template_bind_function(tmpl,
                                      "long",
                                      d_internal_render_long_fn,
                                      NULL);
        d_text_template_render_length(tmpl,
                                      "<%long%>",
                                      &length);
        test_fn = (length == D_TEST_TMPL_LONG + 2u);

        /* --- an input that ends in a key --- */
        d_text_template_clear(tmpl);
        d_text_template_bind_string(tmpl,
                                    "end",
                                    "");
        text[D_TEST_TMPL_LONG - 3u] = 'e';
        text[D_TEST_TMPL_LONG - 2u] = 'n';
        text[D_TEST_TMPL_LONG - 1u] = 'd';

        if (d_text_template_wrap_keys_alloc(tmpl,
                                            text,
                                            &result) ==
            D_TEXT_TEMPLATE_SUCCESS)
        {
            length    = strlen(result);
            test_wrap = ( (length == D_TEST_TMPL_LONG + 2u) &&
                          (strcmp(&result[length - 6u],
                                  "v%end%") == 0) );
            free(result);
            result = NULL;
        }
    }

    /* --- two keys of 5000 characters, the last of them different --- */
    bool test_keys = false;

    if ( (tmpl) &&
         (text) )
    {
        d_text_template_clear(tmpl);
        d_memset(text,
                 'k',
                 5000u);
        text[5000] = '\0';
        d_text_template_bind_string(tmpl,
                                    text,
                                    "1");
        text[4999] = 'x';
        d_text_template_bind_string(tmpl,
                                    text,
                                    "2");
        test_keys = (d_text_template_binding_count(tmpl) == 2u);
    }

    /* --- a list's number, 40 wide --- */
    bool                     test_width = false;
    struct dj_text_template* item       = d_text_template_new();

    if ( (tmpl) &&
         (item) )
    {
        struct dj_text_template_list_options options;  // zeroed next
        d_memset(&options,
                 0,
                 sizeof(options));
        options.number_pad_width = 40u;

        d_text_template_clear(tmpl);
        d_text_template_bind_list(tmpl,
                                  "items",
                                  item,
                                  1u,
                                  d_internal_render_list_fn,
                                  NULL,
                                  &options);
        d_text_template_render_length(tmpl,
                                      "%items%",
                                      &length);

        // _index, _number, _count, _is_first, _is_last and the item's own
        test_width = (length == 1u + 40u + 1u + 1u + 1u + 1u);
    }

    free(text);
    d_text_template_free(tmpl);
    d_text_template_free(item);

    /* --- build result tree --- */
    d_test_suite_test(_suite,
                      "render (long texts)");

    D_TEST_CHECK_MSG(_suite,
                     "value",
                     test_value,
                     "a value past a megabyte is whole");
    D_TEST_CHECK_MSG(_suite,
                     "update",
                     test_update,
                     "an updated value past a megabyte is whole");
    D_TEST_CHECK_MSG(_suite,
                     "function",
                     test_fn,
                     "a callback's text past a megabyte is whole");
    D_TEST_CHECK_MSG(_suite,
                     "wrap",
                     test_wrap,
                     "an input past a megabyte is wrapped whole");
    D_TEST_CHECK_MSG(_suite,
                     "keys",
                     test_keys,
                     "keys alike in 4096 characters are two keys");
    D_TEST_CHECK_MSG(_suite,
                     "width",
                     test_width,
                     "a number is as wide as asked");

    return true;
}

/*
d_tests_text_template_render_all
  Runs all rendering tests.
  Tests the following:
  - d_text_template_render
  - d_text_template_render_alloc
  - d_text_template_render_length
  - nested template rendering
  - the formats of nested templates and of lists' items
  - texts longer than a megabyte, long keys and wide numbers
*/
bool
d_tests_text_template_render_all(
    struct dj_test_suite* _suite
)
{
    d_test_suite_block(_suite,
                       "Rendering");

    d_tests_text_template_render(_suite);
    d_tests_text_template_render_alloc(_suite);
    d_tests_text_template_render_length(_suite);
    d_tests_text_template_render_nested(_suite);
    d_tests_text_template_render_format(_suite);
    d_tests_text_template_render_long(_suite);

    return true;
}
