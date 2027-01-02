/*******************************************************************************
* djinterp [tools]                                             consumer_math_c.c
*
*   A C program against an installed djinterp whose build made math's library
* (DJINTERP_MATH_LIBRARY): the expression language's calls for C, and its
* djin's record.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/tools/install/consumer_math_c.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/
// std
#include <stddef.h>  // NULL
#include <stdio.h>   // fprintf
#include <string.h>  // strcmp, strlen
// djinterp
#include <djinterp/modules/math/c/expr/expr.h>  // d_math_expr_parse, ...
#include <djinterp/modules/math/c/math_djin.h>  // d_math_djin_record


// D_CONSUMER_CHECK
//   macro: counts a check that is false, and says which.
#define D_CONSUMER_CHECK(condition)                                            \
    do                                                                         \
    {                                                                          \
        if (!(condition))                                                      \
        {                                                                      \
            ++failed;                                                          \
            fprintf(stderr, "consumer_math_c: %s\n", #condition);              \
        }                                                                      \
    } while (0)

int
main(void)
{
    static const char text[] = "x ^ 2";

    int                         failed = 0;
    double                      result = 0.0;
    struct dj_math_expr*        square = NULL;
    struct dj_math_expr*        slope  = NULL;
    struct dj_math_expr_binding x      = { "x", d_math_value_none() };
    struct dj_math_value        value  = d_math_value_none();
    struct dj_math_expr_error   why;

    // a term, its derivative, and the derivative's value at 3
    D_CONSUMER_CHECK(d_math_expr_parse(text, strlen(text), NULL, &square,
                                       &why) == D_MATH_EXPR_STATUS_OK);
    D_CONSUMER_CHECK(d_math_expr_derivative(square, "x", 1u, NULL, &slope,
                                            &why) == D_MATH_EXPR_STATUS_OK);
    x.value = d_math_value_from_d(3.0);
    D_CONSUMER_CHECK(d_math_expr_evaluate(slope, &x, 1u,
                                          D_MATH_EXPR_TYPE_DOUBLE, NULL,
                                          &value, &why) ==
                     D_MATH_EXPR_STATUS_OK);
    D_CONSUMER_CHECK(d_math_value_to_d(&result, value));
    D_CONSUMER_CHECK(result == 6.0);
    d_math_value_release(&value);
    d_math_expr_free(slope);
    d_math_expr_free(square);

    // the djin, over the interpreter
    D_CONSUMER_CHECK(strcmp(d_math_djin_record()->name, "math") == 0);

    return (failed == 0) ? 0 : 1;
}
