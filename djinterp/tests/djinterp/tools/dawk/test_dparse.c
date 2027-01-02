/*******************************************************************************
* djinterp [tools]                                                 test_dparse.c
*
*   Unit tests for the scanner and parser.
*     Each case is a program and the shape its tree should have, written in a
* parenthesised form that makes precedence and associativity visible. That is
* the only property worth asserting at this layer: whether the tree groups the
* way POSIX says, not whether it evaluates, which nothing here can yet do.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/tools/dawk/test_dparse.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "../../../../inc/djinterp/tools/dawk/dparse.h"  // corresponding header
// std
#include <stdarg.h>  // va_list, va_start, va_end
#include <stdio.h>   // printf, snprintf
#include <stdlib.h>  // malloc, free
#include <string.h>  // memcpy, strlen, strcmp, strstr


static int    dj_internal_checks    = 0;
static int    dj_internal_failed    = 0;
static char   dj_internal_out[4096];
static size_t dj_internal_used;

// forward declarations
/**
 * @brief Appends formatted text to the rendering buffer.
 *
 * @param[in] _format  a printf format, and its values.
 */
static
void
d_tests_emit(
    const char* _format,
    ...
);

/**
 * @brief Renders one node in the parenthesised form the expectations use.
 *
 * @param[in] _node  the node to render; may be NULL.
 */
static
void
d_tests_show(
    struct dj_awk_node* _node
);

/*
d_tests_emit
  As vsnprintf writes, past what the buffer holds already; what does not fit is
cut off.
*/
static
void
d_tests_emit(
    const char* _format,
    ...
)
{
    va_list args;

    va_start(args,
             _format);

    const int written = vsnprintf(&dj_internal_out[dj_internal_used],
                                  sizeof(dj_internal_out) - dj_internal_used,
                                  _format,
                                  args);

    va_end(args);

    // a truncated rendering still leaves the buffer terminated
    if ( (written > 0) &&
         ((size_t)written < (sizeof(dj_internal_out) - dj_internal_used)) )
    {
        dj_internal_used += (size_t)written;
    }

    return;
}

/**
 * @brief Renders a node's variadic children, separated.
 *
 * @param[in] _node       the node whose list to render.
 * @param[in] _separator  the text placed between children.
 */
static
void
d_tests_show_list(
    struct dj_awk_node* _node,
    const char*         _separator
)
{
    for (size_t at = 0; at < _node->count; ++at)
    {
        // the separator joins children rather than leading them
        if (at > 0)
        {
            d_tests_emit("%s",
                         _separator);
        }

        d_tests_show(_node->list[at]);
    }

    return;
}

/**
 * @brief Renders one node in the parenthesised form the expectations use.
 *
 * @param[in] _node  the node to render; may be NULL.
 */
static
void
d_tests_show(
    struct dj_awk_node* _node
)
{
    // an absent child renders as a placeholder rather than vanishing
    if (!_node)
    {
        d_tests_emit("_");

        return;
    }

    switch (_node->kind)
    {
        case D_AWK_N_NUMBER: d_tests_emit("%g",
                                          _node->number);   break;
        case D_AWK_N_STRING: d_tests_emit("\"%s\"",
                                          _node->text); break;
        case D_AWK_N_REGEX:  d_tests_emit("/%s/",
                                          _node->text);   break;
        case D_AWK_N_VAR:    d_tests_emit("%s",
                                          _node->text);     break;
        case D_AWK_N_NEXT:   d_tests_emit("next");                break;
        case D_AWK_N_BREAK:  d_tests_emit("break");               break;
        case D_AWK_N_CONTINUE: d_tests_emit("continue");          break;

        case D_AWK_N_FIELD:
            d_tests_emit("$(");
            d_tests_show(_node->a);
            d_tests_emit(")");
            break;

        case D_AWK_N_INDEX:
            d_tests_emit("%s[",
                         _node->a->text);
            d_tests_show_list(_node,
                              ",");
            d_tests_emit("]");
            break;

        case D_AWK_N_ASSIGN:
        case D_AWK_N_BINARY:
        case D_AWK_N_MATCH:
            d_tests_emit("(%s ",
                         d_awk_token_name(_node->op));
            d_tests_show(_node->a);
            d_tests_emit(" ");
            d_tests_show(_node->b);
            d_tests_emit(")");
            break;

        case D_AWK_N_UNARY:
            d_tests_emit("(%s ",
                         d_awk_token_name(_node->op));
            d_tests_show(_node->a);
            d_tests_emit(")");
            break;

        case D_AWK_N_CONCAT:
            d_tests_emit("(cat ");
            d_tests_show(_node->a);
            d_tests_emit(" ");
            d_tests_show(_node->b);
            d_tests_emit(")");
            break;

        case D_AWK_N_TERNARY:
            d_tests_emit("(?: ");
            d_tests_show(_node->a);
            d_tests_emit(" ");
            d_tests_show(_node->b);
            d_tests_emit(" ");
            d_tests_show(_node->c);
            d_tests_emit(")");
            break;

        case D_AWK_N_GROUPLIST:
            d_tests_emit("list[");
            d_tests_show_list(_node,
                              ",");
            d_tests_emit("]");
            break;

        case D_AWK_N_IN:
            d_tests_emit("(in [");
            d_tests_show_list(_node,
                              ",");
            d_tests_emit("] %s)",
                         _node->b->text);
            break;

        case D_AWK_N_PREINCR:
            d_tests_emit("(pre%s ",
                         d_awk_token_name(_node->op));
            d_tests_show(_node->a);
            d_tests_emit(")");
            break;

        case D_AWK_N_POSTINCR:
            d_tests_emit("(post%s ",
                         d_awk_token_name(_node->op));
            d_tests_show(_node->a);
            d_tests_emit(")");
            break;

        case D_AWK_N_CALL:
            d_tests_emit("%s(",
                         _node->text);
            d_tests_show_list(_node,
                              ",");
            d_tests_emit(")");
            break;

        case D_AWK_N_BUILTIN:
            d_tests_emit("@%s(",
                         _node->text);
            d_tests_show_list(_node,
                              ",");
            d_tests_emit(")");
            break;

        case D_AWK_N_BLOCK:
            d_tests_emit("{");
            d_tests_show_list(_node,
                              "; ");
            d_tests_emit("}");
            break;

        case D_AWK_N_EXPR_STMT:
            d_tests_show(_node->a);
            break;

        case D_AWK_N_PRINT:
        case D_AWK_N_PRINTF:
            d_tests_emit((_node->kind == D_AWK_N_PRINT) ? "print("
                                                        : "printf(");
            d_tests_show_list(_node,
                              ",");
            d_tests_emit(")");

            // a redirection is rendered so that dropping one is visible
            if (_node->b)
            {
                d_tests_emit("%s",
                             d_awk_token_name(_node->op));
                d_tests_show(_node->b);
            }

            break;

        case D_AWK_N_IF:
            d_tests_emit("if(");
            d_tests_show(_node->a);
            d_tests_emit(")");
            d_tests_show(_node->b);

            // the alternative is optional
            if (_node->c)
            {
                d_tests_emit("else");
                d_tests_show(_node->c);
            }

            break;

        case D_AWK_N_WHILE:
            d_tests_emit("while(");
            d_tests_show(_node->a);
            d_tests_emit(")");
            d_tests_show(_node->b);
            break;

        case D_AWK_N_DO:
            d_tests_emit("do");
            d_tests_show(_node->a);
            d_tests_emit("while(");
            d_tests_show(_node->b);
            d_tests_emit(")");
            break;

        case D_AWK_N_FOR:
            d_tests_emit("for(");
            d_tests_show(_node->a);
            d_tests_emit(";");
            d_tests_show(_node->b);
            d_tests_emit(";");
            d_tests_show(_node->c);
            d_tests_emit(")");
            d_tests_show(_node->d);
            break;

        case D_AWK_N_FORIN:
            d_tests_emit("forin(%s in %s)",
                         _node->a->text,
                         _node->b->text);
            d_tests_show(_node->d);
            break;

        case D_AWK_N_EXIT:
            d_tests_emit("exit(");
            d_tests_show(_node->a);
            d_tests_emit(")");
            break;

        case D_AWK_N_RETURN:
            d_tests_emit("return(");
            d_tests_show(_node->a);
            d_tests_emit(")");
            break;

        case D_AWK_N_DELETE:
            d_tests_emit("del %s[",
                         _node->a->text);
            d_tests_show_list(_node,
                              ",");
            d_tests_emit("]");
            break;

        case D_AWK_N_GETLINE:
            d_tests_emit("getline");

            // the target is optional and defaults to $0
            if (_node->a)
            {
                d_tests_emit(" ");
                d_tests_show(_node->a);
            }

            // the source is a file, a command, or the main input
            if (_node->op == D_AWK_TOK_LT)
            {
                d_tests_emit(" <");
                d_tests_show(_node->b);
            }
            else if (_node->op == D_AWK_TOK_PIPE)
            {
                d_tests_emit(" |");
                d_tests_show(_node->b);
            }

            break;

        case D_AWK_N_DELETE_ALL:
            d_tests_emit("del %s",
                         _node->a->text);
            break;

        default:
            d_tests_emit("?%d",
                         (int)_node->kind);
            break;
    }

    return;
}

/**
 * @brief Parses a program and compares its rendered tree against an
 *        expectation.
 *
 * @param[in] _source    the program text.
 * @param[in] _expected  the expected rendering, or NULL to expect a parse
 *                       failure.
 */
static
void
d_tests_expect(
    const char* _source,
    const char* _expected
)
{
    dj_internal_used    = 0;
    dj_internal_out[0]  = '\0';
    dj_internal_checks++;

    struct dj_awk_program* program = d_awk_parse(_source,
                                                 strlen(_source),
                                                 "-");

    // a program that fails to parse matches only a NULL expectation
    if (!program)
    {
        // report the failure only when a tree was expected
        if (_expected)
        {
            dj_internal_failed++;
            printf("  FAIL  %s\n        did not parse: %s\n",
                   _source,
                   d_awk_parse_error());
        }

        return;
    }

    // a program that parses matches only a non-NULL expectation
    if (!_expected)
    {
        dj_internal_failed++;
        printf("  FAIL  %s\n        parsed but should have been rejected\n",
               _source);
        d_awk_program_free(program);

        return;
    }

    // functions are rendered before the rules that may call them
    for (size_t at = 0; at < program->function_count; ++at)
    {
        d_tests_emit("fn %s/%zu",
                     program->functions[at].name,
                     program->functions[at].param_count);
        d_tests_show(program->functions[at].body);
        d_tests_emit(" ");
    }

    for (size_t at = 0; at < program->rule_count; ++at)
    {
        struct dj_awk_rule* const rule = &program->rules[at];

        // the pattern renders as its kind, its expression, or a wildcard
        if (rule->kind == D_AWK_RULE_BEGIN)
        {
            d_tests_emit("BEGIN");
        }
        else if (rule->kind == D_AWK_RULE_END)
        {
            d_tests_emit("END");
        }
        else if (rule->pattern)
        {
            d_tests_show(rule->pattern);

            // a range carries a second pattern that ends it
            if (rule->pattern_end)
            {
                d_tests_emit(",");
                d_tests_show(rule->pattern_end);
            }
        }
        else
        {
            d_tests_emit("*");
        }

        // a main rule may omit its action
        if (rule->action)
        {
            d_tests_show(rule->action);
        }

        d_tests_emit(" ");
    }

    // trim the separator the loop leaves behind
    if ( (dj_internal_used > 0) &&
         (dj_internal_out[dj_internal_used - 1u] == ' ') )
    {
        dj_internal_out[--dj_internal_used] = '\0';
    }

    // compare the rendering against the expectation
    if (strcmp(dj_internal_out,
               _expected) != 0)
    {
        dj_internal_failed++;
        printf("  FAIL  %s\n        expected %s\n        got      %s\n",
               _source,
               _expected,
               dj_internal_out);
    }

    d_awk_program_free(program);

    return;
}

/*
d_tests_precedence
  brief description
  Tests the following:
  - multiplication binds tighter than addition
  - exponentiation associates to the right and outranks unary minus
  - concatenation binds looser than addition and tighter than comparison
  - the relational operators do not associate
  - assignment associates to the right
*/
static
void
d_tests_precedence(void)
{
    printf("precedence\n");

    d_tests_expect("BEGIN { print 1 + 2 * 3 }",
                   "BEGIN{print((+ 1 (* 2 3)))}");
    d_tests_expect("BEGIN { x = 2 ^ 3 ^ 2 }",
                   "BEGIN{(= x (^ 2 (^ 3 2)))}");
    d_tests_expect("BEGIN { x = -2 ^ 2 }",
                   "BEGIN{(= x (- (^ 2 2)))}");
    d_tests_expect("BEGIN { print 1 2, 3 }",
                   "BEGIN{print((cat 1 2),3)}");
    d_tests_expect("BEGIN { print 1 + 2 3 }",
                   "BEGIN{print((cat (+ 1 2) 3))}");
    d_tests_expect("BEGIN { x = a < b c }",
                   "BEGIN{(= x (< a (cat b c)))}");
    d_tests_expect("BEGIN { x = y = 1 }",
                   "BEGIN{(= x (= y 1))}");
    d_tests_expect("BEGIN { x = 1 ? 2 : 3 ? 4 : 5 }",
                   "BEGIN{(= x (?: 1 2 (?: 3 4 5)))}");

    // a < b < c is not a comparison against a truth value
    d_tests_expect("BEGIN { x = 1 < 2 < 3 }",
                   NULL);

    return;
}

/*
d_tests_patterns
  brief description
  Tests the following:
  - a rule may carry a pattern, an action, or both
  - a comma between patterns makes a range
  - a bare regular expression is a pattern in its own right
*/
static
void
d_tests_patterns(void)
{
    printf("patterns\n");

    d_tests_expect("{ print }",
                   "*{print()}");
    d_tests_expect("/x/",
                   "/x/");
    d_tests_expect("NR==1, NR==3 { print }",
                   "(== NR 1),(== NR 3){print()}");
    d_tests_expect("$1 ~ /a/ && $2 !~ /b/ { n++ }",
                   "(&& (~ $(1) /a/) (!~ $(2) /b/)){(post++ n)}");
    d_tests_expect("BEGIN { x = 1 } { y = 2 } END { z = 3 }",
                   "BEGIN{(= x 1)} *{(= y 2)} END{(= z 3)}");

    // BEGIN and END are not patterns and cannot stand alone
    d_tests_expect("BEGIN",
                   NULL);

    return;
}

/*
d_tests_statements
  brief description
  Tests the following:
  - the control structures, including both forms of for
  - a redirection on print is captured rather than dropped
  - delete of one element and of a whole array
  - functions, whose extra parameters are awk's locals
  - a semicolon after a control header is the body, the empty statement,
    and not a terminator before it
*/
static
void
d_tests_statements(void)
{
    printf("statements\n");

    d_tests_expect("{ while (i<3) ; i++ }",
                   "*{while((< i 3)){}; (post++ i)}");
    d_tests_expect("{ for (;;)\n ;\n n++ }",
                   "*{for(_;_;_){}; (post++ n)}");
    d_tests_expect("{ if (x) ; else y = 1 }",
                   "*{if(x){}else(= y 1)}");
    d_tests_expect("{ for (k in a) ; n++ }",
                   "*{forin(k in a){}; (post++ n)}");

    d_tests_expect("{ if ($1 > 2) print \"b\"; else print \"s\" }",
                   "*{if((> $(1) 2))print(\"b\")elseprint(\"s\")}");
    d_tests_expect("{ while (i<3) i++ }",
                   "*{while((< i 3))(post++ i)}");
    d_tests_expect("{ do i++; while (i<3) }",
                   "*{do(post++ i)while((< i 3))}");
    d_tests_expect("{ for (i=0; i<3; i++) s+=i }",
                   "*{for((= i 0);(< i 3);(post++ i))(+= s i)}");
    d_tests_expect("{ for (k in a) print k }",
                   "*{forin(k in a)print(k)}");
    d_tests_expect("{ print $1 > \"f\" }",
                   "*{print($(1))>\"f\"}");
    d_tests_expect("{ delete a[1]; delete a }",
                   "*{del a[1]; del a}");
    d_tests_expect("{ a[$1,$2]++ }",
                   "*{(post++ a[$(1),$(2)])}");
    d_tests_expect("{ print (1,2) in a }",
                   "*{print((in [1,2] a))}");

    // a parenthesised list with no `in` after it is print's argument list
    d_tests_expect("{ print (1,2) }",
                   "*{print(1,2)}");
    d_tests_expect("{ print ($1,$2) > \"f\" }",
                   "*{print($(1),$(2))>\"f\"}");
    d_tests_expect("{ printf (\"%s-%s\", $1, $2) }",
                   "*{printf(\"%s-%s\",$(1),$(2))}");
    d_tests_expect("function f(x, y,  t) { return x+y }\n{ print f(1,2) }",
                   "fn f/3{return((+ x y))} *{print(f(1,2))}");
    d_tests_expect("{ print substr($0,1,3), length }",
                   "*{print(@substr($(0),1,3),@length())}");

    return;
}

/*
d_tests_getline
  brief description
  Tests the following:
  - all six forms build a tree, so the grammar can be run over real programs
  - `<` after getline opens a source file rather than comparing
  - `|` is this operator only when getline follows, leaving print's pipe alone
  - the pipe binds tighter than a comparison, as a reference awk runs it
  - a target that parses but cannot be assigned to is rejected
  - a token that cannot be a target concatenates rather than failing
  - it is an operand: a concatenation's, and what return gives
  - what a command's pipe gives is an operand of the operators that bind
    tighter, and of a concatenation
  - a pattern may not follow another on its line; an END may
*/
static
void
d_tests_getline(void)
{
    printf("getline\n");

    d_tests_expect("{ r = getline }",
                   "*{(= r getline)}");
    d_tests_expect("{ r = getline x }",
                   "*{(= r getline x)}");
    d_tests_expect("{ r = (getline < \"f\") }",
                   "*{(= r getline <\"f\")}");
    d_tests_expect("{ r = (getline x < \"f\") }",
                   "*{(= r getline x <\"f\")}");
    d_tests_expect("{ r = (\"c\" | getline) }",
                   "*{(= r getline |\"c\")}");
    d_tests_expect("{ r = (\"c\" | getline x) }",
                   "*{(= r getline x |\"c\")}");

    // the pipe binds tighter than the comparison beside it
    d_tests_expect("{ while (\"c\" | getline line > 0) n++ }",
                   "*{while((> getline line |\"c\" 0))(post++ n)}");

    // a bare pipe after print is still redirection, not this operator
    d_tests_expect("{ print $1 | \"sort\" }",
                   "*{print($(1))|\"sort\"}");

    // parentheses restore `>` as a comparison inside a print argument list
    d_tests_expect("{ print $1 > \"f\" }",
                   "*{print($(1))>\"f\"}");
    d_tests_expect("{ print ($1 > 2) }",
                   "*{print((> $(1) 2))}");
    d_tests_expect("{ print length(a) > 0 }",
                   "*{print(@length(a))>0}");
    d_tests_expect("{ print (length(a) > 0) }",
                   "*{print((> @length(a) 0))}");

    // a token that cannot be a target is not an error: it concatenates,
    // which is what a reference awk does with `getline 3`
    d_tests_expect("{ x = getline 3 }",
                   "*{(= x (cat getline 3))}");

    // a target that parses but cannot be assigned to is an error
    d_tests_expect("{ getline a++ }",
                   NULL);

    // an operand like another
    d_tests_expect("{ x = \"a\" getline }",
                   "*{(= x (cat \"a\" getline))}");
    d_tests_expect("function f() { return getline }",
                   "fn f/0{return(getline)}");
    d_tests_expect("{ r = \"c\" | getline + 1 }",
                   "*{(= r (+ getline |\"c\" 1))}");
    d_tests_expect("{ r = \"c\" | getline x y }",
                   "*{(= r (cat getline x |\"c\" y))}");
    d_tests_expect("\"c\" | getline (x) { n++ }",
                   "(cat getline |\"c\" x){(post++ n)}");

    // two patterns on a line, with nothing between them, are no two rules
    d_tests_expect("k in a k in b",
                   NULL);
    d_tests_expect("k in a; k in b",
                   "(in [k] a) (in [k] b)");
    d_tests_expect("/x/ END { n++ }",
                   "/x/ END{(post++ n)}");

    return;
}

/*
d_tests_lexical
  brief description
  Tests the following:
  - a slash divides after an operand and opens a regexp otherwise
  - a newline terminates a rule but not a continued expression
  - comments and escaped newlines are invisible to the parser
  - a CR LF line break reads as a LF one, after a backslash too
  - an empty regular expression reads as one, though it is the first token
    of the program, for which nothing has been stored yet
  - getline is rejected with a diagnostic rather than silently mis-parsed
*/
static
void
d_tests_lexical(void)
{
    printf("lexical rules\n");

    d_tests_expect("BEGIN { x = a / b / c }",
                   "BEGIN{(= x (/ (/ a b) c))}");
    d_tests_expect("BEGIN { x = 1; y /= 2 }",
                   "BEGIN{(= x 1); (/= y 2)}");
    d_tests_expect("$0 ~ /a\\/b/ { print }",
                   "(~ $(0) /a\\/b/){print()}");
    d_tests_expect("BEGIN { x = 1 &&\n 2 }",
                   "BEGIN{(= x (&& 1 2))}");
    d_tests_expect("BEGIN { x = 1 # note\n y = 2 }",
                   "BEGIN{(= x 1); (= y 2)}");
    d_tests_expect("BEGIN { x = 1 + \\\n 2 }",
                   "BEGIN{(= x (+ 1 2))}");

    // a backslash before a newline continues a string literal too
    d_tests_expect("BEGIN { x = \"a\\\nb\" }",
                   "BEGIN{(= x \"ab\")}");

    // a script saved with CRLF endings reads as the same script with LF: a
    // backslash before a CR LF continues the line and the literal alike
    d_tests_expect("BEGIN { x = 1 + \\\r\n 2 }\r\n",
                   "BEGIN{(= x (+ 1 2))}");
    d_tests_expect("BEGIN { x = 1 &&\r\n 2 }",
                   "BEGIN{(= x (&& 1 2))}");
    d_tests_expect("BEGIN { x = \"a\\\r\nb\" }",
                   "BEGIN{(= x \"ab\")}");

    // a carriage return alone breaks no line, so it continues nothing
    d_tests_expect("BEGIN { x = 1 + \\\r 2 }",
                   NULL);
    d_tests_expect("BEGIN { x = \"\\101\\tB\" }",
                   "BEGIN{(= x \"A\tB\")}");
    d_tests_expect("{ n = split($0, a, /,/) }",
                   "*{(= n @split($(0),a,/,/))}");

    // an empty literal is a pattern like another, with nothing read before
    d_tests_expect("//",
                   "//");
    d_tests_expect("!// { print }",
                   "(! //){print()}");

    // POSIX reserves `function` and not `func`, so this program is legal
    d_tests_expect("BEGIN { func = 5 }",
                   "BEGIN{(= func 5)}");

    // a malformed pattern is a program error, not a runtime one
    d_tests_expect("$0 ~ /[a/ { print }",
                   NULL);
    d_tests_expect("{ 1 +* 2 }",
                   NULL);
    d_tests_expect("{ print \"unterminated }",
                   NULL);

    return;
}

/*
d_tests_builtins
  brief description
  Tests the following:
  - a builtin called with too few or too many arguments is a syntax error
  - split's second argument must be an array name
  - the target sub and gsub write back to must be a variable, field or
    element, and a string constant is refused rather than crashing the run
*/
static
void
d_tests_builtins(void)
{
    printf("builtin calls\n");

    d_tests_expect("BEGIN { x = atan2(1) }",
                   NULL);
    d_tests_expect("BEGIN { x = substr(\"a\", 1, 2, 3) }",
                   NULL);
    d_tests_expect("BEGIN { x = rand(1) }",
                   NULL);
    d_tests_expect("BEGIN { x = index(\"a\") }",
                   NULL);
    d_tests_expect("BEGIN { n = split(\"a b\", 1) }",
                   NULL);
    d_tests_expect("BEGIN { gsub(/a/, \"b\", \"banana\") }",
                   NULL);
    d_tests_expect("BEGIN { sub(/a/, \"b\", x y) }",
                   NULL);
    d_tests_expect("{ sub(/a/, \"b\", $2) }",
                   "*{@sub(/a/,\"b\",$(2))}");
    d_tests_expect("{ n = gsub(/a/, \"b\", t[1]) }",
                   "*{(= n @gsub(/a/,\"b\",t[1]))}");
    d_tests_expect("{ print length, length(), length($1) }",
                   "*{print(@length(),@length(),@length($(1)))}");

    return;
}

/**
 * @brief Parses a text, a piece said over and over, and a text after it, and
 *        checks what came of it.
 *
 * @param[in] _first    what the program begins with.
 * @param[in] _piece    the piece.
 * @param[in] _count    how often it is said.
 * @param[in] _last     what the program ends with.
 * @param[in] _refused  whether it nests too deep, and must be refused.
 */
static
void
d_tests_expect_long(
    const char* _first,
    const char* _piece,
    size_t      _count,
    const char* _last,
    bool        _refused
)
{
    const size_t first  = strlen(_first);
    const size_t piece  = strlen(_piece);
    const size_t last   = strlen(_last);
    const size_t length = first + (piece * _count) + last;
    char* const  source = malloc(length + 1u);

    dj_internal_checks++;

    // a program that cannot be held is no failure of the parser's
    if (!source)
    {
        printf("  skipped: %zu bytes of program\n",
               length);

        return;
    }

    memcpy(source,
           _first,
           first);

    for (size_t at = 0; at < _count; ++at)
    {
        memcpy(&source[first + (at * piece)],
               _piece,
               piece);
    }

    memcpy(&source[first + (_count * piece)],
           _last,
           last + 1u);

    struct dj_awk_program* const program = d_awk_parse(source,
                                                       length,
                                                       "-");
    const char* const            error   = d_awk_parse_error();
    const bool                   refused = ( (!program)  &&
                                             (error)     &&
                                             (strstr(error,
                                                     "nested too deep") !=
                                              NULL) );

    // a chain is read whole, however long; a nest as deep as this is refused
    if (refused != _refused)
    {
        dj_internal_failed++;
        printf("  FAIL  %s%s... %zu times: %s\n",
               _first,
               _piece,
               _count,
               (program) ? "read" : error);
    }

    d_awk_program_free(program);
    free(source);

    return;
}

/*
d_tests_depth
  A chain of operators takes no stack however long it is; what nests takes
some, and is refused before there is none left.
  Tests the following:
  - 300,000 terms of a sum, a concatenation and an and are read and released
  - as many parentheses, signs, subscripts, blocks, ifs and elses are refused
  - what was read before the refusal is released
*/
static
void
d_tests_depth(void)
{
    const size_t count = 300000u;

    printf("long and deep programs\n");

    d_tests_expect_long("BEGIN { x = 1", " + 1", count, " }",
                        false);
    d_tests_expect_long("BEGIN { x = 1", " \"a\"", count, " }",
                        false);
    d_tests_expect_long("BEGIN { x = 1", " && 1", count, " }",
                        false);
    d_tests_expect_long("BEGIN { x = ", "(", count, "1",
                        true);
    d_tests_expect_long("BEGIN { x = ", "- ", count, "1 }",
                        true);
    d_tests_expect_long("BEGIN { x = ", "a[", count, "1",
                        true);
    d_tests_expect_long("BEGIN { ", "{ ", count, "",
                        true);
    d_tests_expect_long("BEGIN { ", "if (x) ", count, "x = 1 }",
                        true);
    d_tests_expect_long("BEGIN { ", "if (x) y = 1; else ", count, "x = 1 }",
                        true);

    return;
}

/*
main
  Runs every test group and reports the aggregate result.

Parameter(s):
  none.
Return:
  Zero when every check passed, and one otherwise.
*/
int
main(void)
{
    d_tests_precedence();
    d_tests_patterns();
    d_tests_statements();
    d_tests_getline();
    d_tests_lexical();
    d_tests_builtins();
    d_tests_depth();

    printf("\n%d checks, %d failed\n",
           dj_internal_checks,
           dj_internal_failed);

    return (dj_internal_failed == 0) ? 0 : 1;
}
