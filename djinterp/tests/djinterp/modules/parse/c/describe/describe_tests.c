/*******************************************************************************
* djinterp [parse]                                              describe_tests.c
*
*   Expression core v2 as desc describes it: each type's prose at each ring,
* and its facts as desc's JSON machine writes them. See describe_tests.h.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/describe/describe_tests.c
* link(s):   /docs/djinterp/modules/parse/c/expr/expression_core_v2.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.29
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./describe_tests.h"  // corresponding header


//==============================================================================
// FIXTURES
//==============================================================================

// D_TESTS_DESCRIBE_PROSE
//   constant: 1 where the descriptions are compiled with every unit of their
// prose.
#if ( (D_INTERNAL_PARSE_EXPR_DESCRIBE == 1)  &&                               \
      (D_CFG_DESC_UNITS)                     &&                               \
      (D_CFG_DESC_RING_MAX >= 3)             &&                               \
      ((D_CFG_DESC_LAYERS_BUILT & 0x1FF) == 0x1FF) )
    #define D_TESTS_DESCRIBE_PROSE  1
#else
    #define D_TESTS_DESCRIBE_PROSE  0
#endif

// D_TESTS_DESCRIBE_FACTS
//   constant: 1 where the descriptions are compiled with their facts, and
// desc's machines are there to write them.
#if ( (D_INTERNAL_PARSE_EXPR_DESCRIBE == 1)  &&                               \
      (D_CFG_DESC_FACTS)                     &&                               \
      (D_CFG_DESC_MACHINES) )
    #define D_TESTS_DESCRIBE_FACTS  1
#else
    #define D_TESTS_DESCRIBE_FACTS  0
#endif

// D_TESTS_DESCRIBE_NO_PROSE
//   constant: what a test of the prose says it skipped for.
#define D_TESTS_DESCRIBE_NO_PROSE                                             \
    "the descriptions, or part of their prose, are compiled out "             \
    "(D_CFG_PARSE_EXPR_DESCRIBE or a knob of desc's)"

// D_TESTS_DESCRIBE_NO_FACTS
//   constant: what a test of the facts says it skipped for.
#define D_TESTS_DESCRIBE_NO_FACTS                                             \
    "the descriptions, their facts or desc's machines are compiled out "      \
    "(D_CFG_PARSE_EXPR_DESCRIBE or a knob of desc's)"

#if ( (D_TESTS_DESCRIBE_PROSE == 1) ||                                        \
      (D_TESTS_DESCRIBE_FACTS == 1) )

/**
 * @brief A mixfix operator with a lead and a list in rows, as an index is:
 *        `a[1, 2; 3, 4]`.
 *
 * @param[out] _op  the operator.
 */
static void
d_internal_index(
    struct dj_parse_expr_op* _op
)
{
    memset(_op,
           0,
           sizeof(*_op));
    _op->id                            = 5u;
    _op->form                          = D_PARSE_EXPR_FORM_MIXFIX;
    _op->precedence                    = 90;
    _op->mixfix.lead                   = 1u;
    _op->mixfix.parts                  = 2u;
    _op->mixfix.list_hole              = 1u;
    _op->mixfix.part[0]                = 20u;
    _op->mixfix.part[1]                = 21u;
    _op->mixfix.part_spelling[0]       = "[";
    _op->mixfix.separator              = 22u;
    _op->mixfix.separator_spelling     = ",";
    _op->mixfix.row_separator          = 23u;
    _op->mixfix.row_separator_spelling = ";";
    _op->mixfix.row_op                 = 6u;
    _op->mixfix.rows_op                = 7u;
    _op->mixfix.max_items              =
        (uint16_t)D_PARSE_EXPR_ITEMS_UNBOUNDED;
    _op->mixfix.hole_mode              = 2u;

    return;
}

/**
 * @brief A term of an application, a leaf and a hole: `(x) *`, its operand
 *        after the operator missing.
 *
 * @param[out] _term   the term.
 * @param[out] _nodes  its nodes' room.
 * @param[out] _args   its children's room.
 */
static void
d_internal_lacking(
    struct dj_parse_expr_term* _term,
    struct dj_parse_expr_node  _nodes[4],
    uint32_t                   _args[2]
)
{
    memset(_term,
           0,
           sizeof(*_term));
    memset(_nodes,
           0,
           4u * sizeof(_nodes[0]));
    _nodes[0].kind   = D_PARSE_EXPR_NODE_LEAF;
    _nodes[0].flags  = D_PARSE_EXPR_NODE_GROUPED;
    _nodes[0].depth  = 1u;
    _nodes[0].op     = 9u;
    _nodes[0].first  = 42u;
    _nodes[0].offset = 1u;
    _nodes[0].length = 1u;
    _nodes[1].kind   = D_PARSE_EXPR_NODE_HOLE;
    _nodes[1].depth  = 1u;
    _nodes[1].offset = 4u;
    _nodes[2].kind   = D_PARSE_EXPR_NODE_APPLY;
    _nodes[2].flags  = D_PARSE_EXPR_NODE_JUXTAPOSED;
    _nodes[2].depth  = 2u;
    _nodes[2].op     = 1u;
    _nodes[2].count  = 2u;
    _nodes[2].length = 4u;
    _args[0]         = 0u;
    _args[1]         = 1u;

    _term->nodes         = _nodes;
    _term->node_count    = 3u;
    _term->node_capacity = 4u;
    _term->args          = _args;
    _term->arg_count     = 2u;
    _term->arg_capacity  = 2u;
    _term->root          = 2u;
    _term->depth         = 2u;
    _term->flags         = D_PARSE_EXPR_TERM_HAS_HOLES;

    return;
}

#endif  // D_TESTS_DESCRIBE_PROSE || D_TESTS_DESCRIBE_FACTS

#if (D_TESTS_DESCRIBE_PROSE == 1)

/**
 * @brief Whether an object's prose at a ring is a text; prints it when not.
 *
 * @param[in] _type      the object's type.
 * @param[in] _object    the object.
 * @param[in] _ring      a D_DESC_RING_ number.
 * @param[in] _expected  the text.
 * @return true when it is, false otherwise.
 */
static bool
d_internal_says(
    const struct dj_desc_type* _type,
    const void*                _object,
    uint32_t                   _ring,
    const char*                _expected
)
{
    char                  text[512] = {0};
    struct dj_desc_buffer buffer    = {0};

    d_desc_buffer_init(&buffer,
                       text,
                       sizeof(text));

    const bool held = ( (d_desc_units_say(_type,
                                          _object,
                                          _ring,
                                          D_DESC_LAYERS_ALL,
                                          0u,
                                          d_desc_put_buffer,
                                          &buffer) == 0) &&
                        (strcmp(text,
                                _expected) == 0) );

    // a description that differs, beside the one expected
    if (!held)
    {
        printf("      said:     [%s]\n      expected: [%s]\n",
               text,
               _expected);
    }

    return held;
}

/**
 * @brief The language's say on two operands side by side: always.
 *
 * @param[in] _ctx    unused.
 * @param[in] _term   unused.
 * @param[in] _left   unused.
 * @param[in] _token  unused.
 * @return true.
 */
static bool
d_internal_allows(
    void*                             _ctx,
    const struct dj_parse_expr_term*  _term,
    uint32_t                          _left,
    const struct dj_parse_expr_token* _token
)
{
    (void)_ctx;
    (void)_term;
    (void)_left;
    (void)_token;

    return true;
}

#endif  // D_TESTS_DESCRIBE_PROSE

#if (D_TESTS_DESCRIBE_FACTS == 1)

// D_TESTS_DESCRIBE_NOT_MIXFIX
//   constant: the end of an operator's facts, for one that is not mixfix.
#define D_TESTS_DESCRIBE_NOT_MIXFIX                                           \
    ",\"keyword_count\":null,\"lead\":null,\"tail\":null,\"list_hole\":null,"  \
    "\"min_items\":null,\"max_items\":null,\"row_operator\":null,"             \
    "\"rows_operator\":null,\"hole_mode\":null}"

// dj_internal_json
//   variable: the last description written, as JSON.
static char dj_internal_json[8192];

/**
 * @brief Writes an object's facts as JSON, to dj_internal_json.
 *
 * @param[in] _type        the object's type.
 * @param[in] _object      the object.
 * @param[in] _layers      the layers wanted.
 * @param[in] _importance  the least important wanted.
 * @param[in] _depth       the levels allowed.
 * @return the description's result.
 */
static int
d_internal_write(
    const struct dj_desc_type* _type,
    const void*                _object,
    uint32_t                   _layers,
    uint8_t                    _importance,
    uint32_t                   _depth
)
{
    struct dj_ostream         os    = {0};
    struct dj_ostream_fixed   fixed = {0};
    struct dj_desc_json_state state = {0};
    struct dj_desc_sink       sink  = {0};

    memset(dj_internal_json,
           0,
           sizeof(dj_internal_json));
    (void)d_ostream_init_fixed(&os,
                               &fixed,
                               dj_internal_json,
                               sizeof(dj_internal_json),
                               1);
    d_desc_json_init(&state,
                     &os,
                     0u);
    d_desc_sink_init(&sink,
                     d_desc_json_machine(),
                     &state);
    sink.layers     = _layers;
    sink.importance = _importance;
    sink.max_depth  = _depth;

    const int result = d_desc_run_facts(&sink,
                                        _type,
                                        _object);

    (void)d_ostream_close(&os);

    return result;
}

/**
 * @brief Whether an object's facts, all of them, are a JSON text; prints them
 *        when not.
 *
 * @param[in] _type      the object's type.
 * @param[in] _object    the object.
 * @param[in] _expected  the text.
 * @return true when they are, false otherwise.
 */
static bool
d_internal_gives(
    const struct dj_desc_type* _type,
    const void*                _object,
    const char*                _expected
)
{
    const bool held = ( (d_internal_write(_type,
                                          _object,
                                          D_DESC_LAYERS_ALL,
                                          3u,
                                          8u) == 0) &&
                        (strcmp(dj_internal_json,
                                _expected) == 0) );

    // facts that differ, beside the ones expected
    if (!held)
    {
        printf("      gave:     %s\n      expected: %s\n",
               dj_internal_json,
               _expected);
    }

    return held;
}

/**
 * @brief A machine's fact that counts, and stops at the third.
 *
 * @param[in,out] _context  how many, a uint32_t.
 * @param[in]     _fact     unused.
 * @return 0 for the first two; 1 from the third on.
 */
static int
d_internal_third(
    void*                      _context,
    const struct dj_desc_fact* _fact
)
{
    uint32_t* const count = (uint32_t*)_context;

    (void)_fact;
    ++(*count);

    return (*count >= 3u) ? 1 : 0;
}

#endif  // D_TESTS_DESCRIBE_FACTS


//==============================================================================
// PROSE
//==============================================================================

/*
d_tests_describe_operator_prose
  An operator, as a person is told of it.
  Tests the following:
  - each form, by its name and its article; a spelling, and none
  - each association, a run that is a chain with what joins it, and a run that
    is one node
  - a mixfix one by its first keyword, its precedence where something reads it,
    its association where it has a tail
  - a group, and a list
  - the name ring is the noun alone
*/
bool
d_tests_describe_operator_prose(void)
{
#if (D_TESTS_DESCRIBE_PROSE == 1)
    const struct dj_desc_type* const type = D_DESC_OF(dj_parse_expr_op);
    struct dj_parse_expr_op          op   = {0};

    // an infix one, by each association
    op.id         = 1u;
    op.form       = D_PARSE_EXPR_FORM_INFIX;
    op.precedence = 50;
    op.spelling   = "+";
    op.assoc      = D_PARSE_EXPR_ASSOC_LEFT;
    op.flags      = D_PARSE_EXPR_OP_FLATTEN;
    D_TEST_REQUIRE(d_internal_says(type,
                                   &op,
                                   D_DESC_RING_NAME,
                                   "expression operator"));
    D_TEST_REQUIRE(d_internal_says(type,
                                   &op,
                                   D_DESC_RING_LINE,
                                   "an infix expression operator spelled '+', "
                                   "with precedence 50"));
    D_TEST_REQUIRE(d_internal_says(type,
                                   &op,
                                   D_DESC_RING_SENTENCE,
                                   "an infix expression operator spelled '+', "
                                   "with precedence 50. Its id is 1. It "
                                   "associates to the left. A run of it is one "
                                   "node."));
    op.flags = 0u;
    op.assoc = D_PARSE_EXPR_ASSOC_RIGHT;
    D_TEST_REQUIRE(d_internal_says(type,
                                   &op,
                                   D_DESC_RING_SENTENCE,
                                   "an infix expression operator spelled '+', "
                                   "with precedence 50. Its id is 1. It "
                                   "associates to the right."));
    op.assoc = D_PARSE_EXPR_ASSOC_NONE;
    D_TEST_REQUIRE(d_internal_says(type,
                                   &op,
                                   D_DESC_RING_SENTENCE,
                                   "an infix expression operator spelled '+', "
                                   "with precedence 50. Its id is 1. It does "
                                   "not stand beside another of its "
                                   "precedence."));
    op.assoc = D_PARSE_EXPR_ASSOC_CHAIN;
    op.join  = 17u;
    D_TEST_REQUIRE(d_internal_says(type,
                                   &op,
                                   D_DESC_RING_SENTENCE,
                                   "an infix expression operator spelled '+', "
                                   "with precedence 50. Its id is 1. A run of "
                                   "operators of its precedence is a chain, "
                                   "its links joined by operator 17."));

    // the other forms, whose association nothing reads
    op.form       = D_PARSE_EXPR_FORM_PREFIX;
    op.precedence = -2;
    op.spelling   = NULL;
    D_TEST_REQUIRE(d_internal_says(type,
                                   &op,
                                   D_DESC_RING_SENTENCE,
                                   "a prefix expression operator with "
                                   "precedence -2. Its id is 1."));
    op.form     = D_PARSE_EXPR_FORM_POSTFIX;
    op.spelling = "!";
    D_TEST_REQUIRE(d_internal_says(type,
                                   &op,
                                   D_DESC_RING_LINE,
                                   "a postfix expression operator spelled "
                                   "'!', with precedence -2"));

    // a mixfix one with a lead, then with a tail, then neither
    d_internal_index(&op);
    D_TEST_REQUIRE(d_internal_says(type,
                                   &op,
                                   D_DESC_RING_SENTENCE,
                                   "a mixfix expression operator begun by "
                                   "'[', with 2 keywords and precedence 90. "
                                   "Its id is 5. Its first hole is a list."));
    op.mixfix.list_hole = 0u;
    op.mixfix.lead      = 0u;
    op.mixfix.tail      = 1u;
    op.assoc            = D_PARSE_EXPR_ASSOC_RIGHT;
    D_TEST_REQUIRE(d_internal_says(type,
                                   &op,
                                   D_DESC_RING_SENTENCE,
                                   "a mixfix expression operator begun by "
                                   "'[', with 2 keywords and precedence 90. "
                                   "Its id is 5. It associates to the "
                                   "right."));
    op.mixfix.tail = 0u;
    op.flags       = D_PARSE_EXPR_OP_TRANSPARENT;
    D_TEST_REQUIRE(d_internal_says(type,
                                   &op,
                                   D_DESC_RING_SENTENCE,
                                   "a mixfix expression operator begun by "
                                   "'[', with 2 keywords. Its id is 5. It is "
                                   "a group, and its one item stands for "
                                   "it."));

    return true;
#else
    D_TEST_SKIP(D_TESTS_DESCRIBE_NO_PROSE);
#endif  // D_TESTS_DESCRIBE_PROSE
}

/*
d_tests_describe_role_prose
  A role, as a person is told of it.
  Tests the following:
  - the token's class and position
  - each kind, and the operator a role begins
  - a role that is there in some modes alone
*/
bool
d_tests_describe_role_prose(void)
{
#if (D_TESTS_DESCRIBE_PROSE == 1)
    const struct dj_desc_type* const type = D_DESC_OF(dj_parse_expr_role);
    struct dj_parse_expr_role        role = {0};

    role.cls      = 4u;
    role.position = D_PARSE_EXPR_OPERAND;
    role.kind     = D_PARSE_EXPR_ROLE_ATOM;
    D_TEST_REQUIRE(d_internal_says(type,
                                   &role,
                                   D_DESC_RING_LINE,
                                   "an expression role of token class 4 in "
                                   "operand position"));
    D_TEST_REQUIRE(d_internal_says(type,
                                   &role,
                                   D_DESC_RING_SENTENCE,
                                   "an expression role of token class 4 in "
                                   "operand position. The token is a leaf."));
    role.position = D_PARSE_EXPR_OPERATOR;
    role.kind     = D_PARSE_EXPR_ROLE_OP;
    role.op       = 12u;
    D_TEST_REQUIRE(d_internal_says(type,
                                   &role,
                                   D_DESC_RING_SENTENCE,
                                   "an expression role of token class 4 in "
                                   "operator position. The token begins "
                                   "operator 12."));
    role.kind  = D_PARSE_EXPR_ROLE_CUSTOM;
    role.modes = 6u;
    D_TEST_REQUIRE(d_internal_says(type,
                                   &role,
                                   D_DESC_RING_SENTENCE,
                                   "an expression role of token class 4 in "
                                   "operator position. A hook of the "
                                   "language's reads the token. It is there "
                                   "only in the modes whose bits make 6."));

    return true;
#else
    D_TEST_SKIP(D_TESTS_DESCRIBE_NO_PROSE);
#endif  // D_TESTS_DESCRIBE_PROSE
}

/*
d_tests_describe_signature_prose
  A signature, as a person is told of it.
  Tests the following:
  - one with nothing, sealed and not
  - its counts, one of each and more
  - what two operands side by side are, with and without the language's say
  - its room, at the detailed ring
*/
bool
d_tests_describe_signature_prose(void)
{
#if (D_TESTS_DESCRIBE_PROSE == 1)
    const struct dj_desc_type* const type =
        D_DESC_OF(dj_parse_expr_signature);
    struct dj_parse_expr_signature   signature = {0};

    D_TEST_REQUIRE(d_internal_says(type,
                                   &signature,
                                   D_DESC_RING_SENTENCE,
                                   "an unsealed, empty expression signature"));
    signature.flags      = D_PARSE_EXPR_SIGNATURE_SEALED;
    signature.op_count   = 1u;
    signature.role_count = 42u;
    D_TEST_REQUIRE(d_internal_says(type,
                                   &signature,
                                   D_DESC_RING_LINE,
                                   "a sealed expression signature with 1 "
                                   "operator and 42 roles"));
    signature.juxtapose = 3u;
    D_TEST_REQUIRE(d_internal_says(type,
                                   &signature,
                                   D_DESC_RING_SENTENCE,
                                   "a sealed expression signature with 1 "
                                   "operator and 42 roles. Two operands side "
                                   "by side are its operator 3."));
    signature.may_juxtapose = d_internal_allows;
    signature.op_capacity   = 16u;
    signature.role_capacity = 64u;
    D_TEST_REQUIRE(d_internal_says(type,
                                   &signature,
                                   D_DESC_RING_DETAILED,
                                   "a sealed expression signature with 1 "
                                   "operator and 42 roles. Two operands side "
                                   "by side are its operator 3, where the "
                                   "language allows it. It has room for 16 "
                                   "operators and 64 roles."));

    return true;
#else
    D_TEST_SKIP(D_TESTS_DESCRIBE_NO_PROSE);
#endif  // D_TESTS_DESCRIBE_PROSE
}

/*
d_tests_describe_node_prose
  A node, as a person is told of it.
  Tests the following:
  - a leaf, an application of one operand and of more, and a hole
  - where each was read, a hole's place with no bytes of its own
  - a group's brackets
*/
bool
d_tests_describe_node_prose(void)
{
#if (D_TESTS_DESCRIBE_PROSE == 1)
    const struct dj_desc_type* const type     = D_DESC_OF(dj_parse_expr_node);
    struct dj_parse_expr_node        nodes[4] = {0};
    uint32_t                         args[2]  = {0};
    struct dj_parse_expr_term        term     = {0};

    d_internal_lacking(&term,
                       nodes,
                       args);
    D_TEST_REQUIRE(d_internal_says(type,
                                   &nodes[0],
                                   D_DESC_RING_SENTENCE,
                                   "an expression node made from a token of "
                                   "class 9. It was read from 1 byte at offset "
                                   "1. It was written in a group's "
                                   "brackets."));
    D_TEST_REQUIRE(d_internal_says(type,
                                   &nodes[1],
                                   D_DESC_RING_SENTENCE,
                                   "an expression node standing for a missing "
                                   "operand. It stands at offset 4."));
    D_TEST_REQUIRE(d_internal_says(type,
                                   &nodes[2],
                                   D_DESC_RING_SENTENCE,
                                   "an expression node applying operator 1 to "
                                   "2 operands. It was read from 4 bytes at "
                                   "offset 0."));
    nodes[2].count = 1u;
    D_TEST_REQUIRE(d_internal_says(type,
                                   &nodes[2],
                                   D_DESC_RING_LINE,
                                   "an expression node applying operator 1 to "
                                   "1 operand"));

    return true;
#else
    D_TEST_SKIP(D_TESTS_DESCRIBE_NO_PROSE);
#endif  // D_TESTS_DESCRIBE_PROSE
}

/*
d_tests_describe_term_prose
  A term, as a person is told of it.
  Tests the following:
  - one with no node, which has no root whatever it holds
  - its nodes and its depth
  - that it lacks operands at the sentence, and how many at the detailed ring,
    where a walk counts them
*/
bool
d_tests_describe_term_prose(void)
{
#if (D_TESTS_DESCRIBE_PROSE == 1)
    const struct dj_desc_type* const type     = D_DESC_OF(dj_parse_expr_term);
    struct dj_parse_expr_node        nodes[4] = {0};
    uint32_t                         args[2]  = {0};
    struct dj_parse_expr_term        term     = {0};

    D_TEST_REQUIRE(d_internal_says(type,
                                   &term,
                                   D_DESC_RING_DETAILED,
                                   "an empty expression term. It has room for "
                                   "0 nodes and 0 arguments."));
    d_internal_lacking(&term,
                       nodes,
                       args);
    D_TEST_REQUIRE(d_internal_says(type,
                                   &term,
                                   D_DESC_RING_LINE,
                                   "an expression term with 3 nodes and a "
                                   "depth of 2"));
    D_TEST_REQUIRE(d_internal_says(type,
                                   &term,
                                   D_DESC_RING_SENTENCE,
                                   "an expression term with 3 nodes and a "
                                   "depth of 2. It lacks operands."));
    D_TEST_REQUIRE(d_internal_says(type,
                                   &term,
                                   D_DESC_RING_DETAILED,
                                   "an expression term with 3 nodes and a "
                                   "depth of 2. It lacks 1 operand. Its root "
                                   "is node 2. It has room for 4 nodes and 2 "
                                   "arguments."));
    term.flags = 0u;
    D_TEST_REQUIRE(d_internal_says(type,
                                   &term,
                                   D_DESC_RING_SENTENCE,
                                   "an expression term with 3 nodes and a "
                                   "depth of 2"));

    return true;
#else
    D_TEST_SKIP(D_TESTS_DESCRIBE_NO_PROSE);
#endif  // D_TESTS_DESCRIBE_PROSE
}


//==============================================================================
// FACTS
//==============================================================================

/*
d_tests_describe_signature_facts
  A signature's facts, whole.
  Tests the following:
  - its own, in order, no two members of one name
  - each operator and each role, under its place, its facts in order; what
    one does not have is null
*/
bool
d_tests_describe_signature_facts(void)
{
#if (D_TESTS_DESCRIBE_FACTS == 1)
    struct dj_parse_expr_op        ops[2]    = {0};
    struct dj_parse_expr_role      roles[2]  = {0};
    struct dj_parse_expr_signature signature = {0};

    ops[0].id         = 1u;
    ops[0].form       = D_PARSE_EXPR_FORM_INFIX;
    ops[0].assoc      = D_PARSE_EXPR_ASSOC_LEFT;
    ops[0].flags      = D_PARSE_EXPR_OP_FLATTEN |
                        D_PARSE_EXPR_OP_COMMUTATIVE;
    ops[0].precedence = 50;
    ops[0].spelling   = "+";
    ops[1].id         = 2u;
    ops[1].form       = D_PARSE_EXPR_FORM_INFIX;
    ops[1].assoc      = D_PARSE_EXPR_ASSOC_RIGHT;
    ops[1].precedence = 60;

    roles[0].cls      = 9u;
    roles[0].position = D_PARSE_EXPR_OPERAND;
    roles[0].kind     = D_PARSE_EXPR_ROLE_ATOM;
    roles[0].flags    = D_PARSE_EXPR_ROLE_CALLABLE;
    roles[1].cls      = 6u;
    roles[1].position = D_PARSE_EXPR_OPERATOR;
    roles[1].kind     = D_PARSE_EXPR_ROLE_OP;
    roles[1].flags    = D_PARSE_EXPR_ROLE_ADJACENT;
    roles[1].op       = 1u;
    roles[1].modes    = 4u;

    signature.ops           = ops;
    signature.op_count      = 2u;
    signature.op_capacity   = 4u;
    signature.roles         = roles;
    signature.role_count    = 2u;
    signature.role_capacity = 8u;
    signature.juxtapose     = 2u;
    signature.flags         = D_PARSE_EXPR_SIGNATURE_SEALED;

    D_TEST_REQUIRE(d_internal_gives(
        D_DESC_OF(dj_parse_expr_signature),
        &signature,
        "{\"type\":\"expression signature\",\"sealed\":true,"
        "\"operator_count\":2,\"role_count\":2,\"juxtapose\":2,"
        "\"juxtapose_asks\":false,\"operator_capacity\":4,"
        "\"role_capacity\":8,"
        "\"operators\":{\"0\":{\"type\":\"expression operator\",\"id\":1,"
        "\"spelling\":\"+\",\"form\":\"infix\",\"precedence\":50,"
        "\"association\":\"left\",\"join\":null,\"flatten\":true,"
        "\"word\":false,\"transparent\":false,\"commutative\":true,"
        "\"associative\":false,\"idempotent\":false"
        D_TESTS_DESCRIBE_NOT_MIXFIX
        ",\"1\":{\"type\":\"expression operator\",\"id\":2,\"spelling\":null,"
        "\"form\":\"infix\",\"precedence\":60,\"association\":\"right\","
        "\"join\":null,\"flatten\":false,\"word\":false,"
        "\"transparent\":false,\"commutative\":false,\"associative\":false,"
        "\"idempotent\":false"
        D_TESTS_DESCRIBE_NOT_MIXFIX
        "},"
        "\"roles\":{\"0\":{\"type\":\"expression role\",\"class\":9,"
        "\"position\":\"operand\",\"kind\":\"atom\",\"operator\":null,"
        "\"modes\":null,\"callable\":true,\"callee\":false,"
        "\"adjacent\":false,\"no_juxtapose\":false},"
        "\"1\":{\"type\":\"expression role\",\"class\":6,"
        "\"position\":\"operator\",\"kind\":\"operator\",\"operator\":1,"
        "\"modes\":4,\"callable\":false,\"callee\":false,\"adjacent\":true,"
        "\"no_juxtapose\":false}"
        "}}"));

    return true;
#else
    D_TEST_SKIP(D_TESTS_DESCRIBE_NO_FACTS);
#endif  // D_TESTS_DESCRIBE_FACTS
}

/*
d_tests_describe_operator_facts
  A mixfix operator's facts, whole.
  Tests the following:
  - its own: its spelling its first keyword's, a list's bounds with none above,
    its rows' operators and its holes' mode
  - each keyword, one with no spelling, and each separator
  - no list, no bounds and no separators; no lead and no tail, no precedence
*/
bool
d_tests_describe_operator_facts(void)
{
#if (D_TESTS_DESCRIBE_FACTS == 1)
    struct dj_parse_expr_op op = {0};

    d_internal_index(&op);
    D_TEST_REQUIRE(d_internal_gives(
        D_DESC_OF(dj_parse_expr_op),
        &op,
        "{\"type\":\"expression operator\",\"id\":5,\"spelling\":\"[\","
        "\"form\":\"mixfix\",\"precedence\":90,\"association\":null,"
        "\"join\":null,\"flatten\":false,\"word\":false,"
        "\"transparent\":false,\"commutative\":false,\"associative\":false,"
        "\"idempotent\":false"
        ",\"keyword_count\":2,\"lead\":true,\"tail\":false,"
        "\"list_hole\":true,\"min_items\":0,\"max_items\":null,"
        "\"row_operator\":6,\"rows_operator\":7,\"hole_mode\":2,"
        "\"keywords\":{\"0\":{\"class\":20,\"spelling\":\"[\"},\"1\":{"
        "\"class\":21,\"spelling\":null}},"
        "\"separator\":{\"class\":22,\"spelling\":\",\"},"
        "\"row_separator\":{\"class\":23,\"spelling\":\";\"}}"));

    op.mixfix.lead      = 0u;
    op.mixfix.list_hole = 0u;
    D_TEST_REQUIRE(d_internal_write(D_DESC_OF(dj_parse_expr_op),
                                    &op,
                                    D_DESC_LAYERS_ALL,
                                    3u,
                                    8u) == 0);
    D_TEST_REQUIRE( (strstr(dj_internal_json,
                            "\"precedence\":null,") != NULL)  &&
                    (strstr(dj_internal_json,
                            "\"min_items\":null,") != NULL)   &&
                    (strstr(dj_internal_json,
                            "\"keywords\":{") != NULL)        &&
                    (strstr(dj_internal_json,
                            "separator") == NULL) );

    return true;
#else
    D_TEST_SKIP(D_TESTS_DESCRIBE_NO_FACTS);
#endif  // D_TESTS_DESCRIBE_FACTS
}

/*
d_tests_describe_term_facts
  A term's facts, whole.
  Tests the following:
  - its own, the holes counted
  - each node under its place, what its kind does not have null, and an
    application's children, each by its place
*/
bool
d_tests_describe_term_facts(void)
{
#if (D_TESTS_DESCRIBE_FACTS == 1)
    struct dj_parse_expr_node nodes[4] = {0};
    uint32_t                  args[2]  = {0};
    struct dj_parse_expr_term term     = {0};

    d_internal_lacking(&term,
                       nodes,
                       args);
    D_TEST_REQUIRE(d_internal_gives(
        D_DESC_OF(dj_parse_expr_term),
        &term,
        "{\"type\":\"expression term\",\"node_count\":3,\"depth\":2,"
        "\"root\":2,\"holes\":1,\"arguments\":2,\"node_capacity\":4,"
        "\"argument_capacity\":2,"
        "\"nodes\":{\"0\":{\"type\":\"expression node\",\"kind\":\"leaf\","
        "\"operator\":null,\"operand_count\":null,\"class\":9,\"value\":42,"
        "\"depth\":1,\"offset\":1,\"length\":1,\"grouped\":true,"
        "\"chain\":false,\"juxtaposed\":false,\"flattened\":false,"
        "\"rows\":false},"
        "\"1\":{\"type\":\"expression node\",\"kind\":\"hole\","
        "\"operator\":null,\"operand_count\":null,\"class\":null,"
        "\"value\":null,\"depth\":1,\"offset\":4,\"length\":0,"
        "\"grouped\":false,\"chain\":false,\"juxtaposed\":false,"
        "\"flattened\":false,\"rows\":false},"
        "\"2\":{\"type\":\"expression node\",\"kind\":\"apply\","
        "\"operator\":1,\"operand_count\":2,\"class\":null,\"value\":null,"
        "\"depth\":2,\"offset\":0,\"length\":4,\"grouped\":false,"
        "\"chain\":false,\"juxtaposed\":true,\"flattened\":false,"
        "\"rows\":false,\"operands\":{\"0\":0,\"1\":1}}"
        "}}"));

    return true;
#else
    D_TEST_SKIP(D_TESTS_DESCRIBE_NO_FACTS);
#endif  // D_TESTS_DESCRIBE_FACTS
}

/*
d_tests_describe_wants
  What a sink is spared.
  Tests the following:
  - a sink that wants no contents is given no level
  - one that wants the headlines alone, at every level
  - one that allows two levels: the nodes, and nothing below them
  - a machine that stops at the third fact is given no fourth, and the
    description says it stopped
*/
bool
d_tests_describe_wants(void)
{
#if (D_TESTS_DESCRIBE_FACTS == 1)
    static const struct dj_desc_machine STOPS =
    {
        NULL, d_internal_third, NULL, NULL, NULL, NULL, NULL
    };
    const struct dj_desc_type* const    type     =
        D_DESC_OF(dj_parse_expr_term);
    struct dj_parse_expr_node           nodes[4] = {0};
    uint32_t                            args[2]  = {0};
    struct dj_parse_expr_term           term     = {0};
    struct dj_desc_sink                 sink     = {0};
    uint32_t                            count    = 0u;

    d_internal_lacking(&term,
                       nodes,
                       args);
    D_TEST_REQUIRE(d_internal_write(
                       type,
                       &term,
                       D_DESC_LAYERS_ALL &
                           ~((uint32_t)1u << (uint32_t)D_DESC_LAYER_CONTENTS),
                       3u,
                       8u) == 0);
    D_TEST_REQUIRE(strcmp(dj_internal_json,
                          "{\"type\":\"expression term\",\"node_count\":3,"
                          "\"depth\":2,\"root\":2,\"holes\":1,"
                          "\"arguments\":2,\"node_capacity\":4,"
                          "\"argument_capacity\":2}") == 0);

    D_TEST_REQUIRE(d_internal_write(type,
                                    &term,
                                    D_DESC_LAYERS_ALL,
                                    0u,
                                    8u) == 0);
    D_TEST_REQUIRE(strcmp(dj_internal_json,
                          "{\"type\":\"expression term\",\"node_count\":3,"
                          "\"depth\":2,\"holes\":1,\"nodes\":{"
                          "\"0\":{\"type\":\"expression node\","
                          "\"kind\":\"leaf\",\"operator\":null,"
                          "\"operand_count\":null,\"class\":9,\"value\":42},"
                          "\"1\":{\"type\":\"expression node\","
                          "\"kind\":\"hole\",\"operator\":null,"
                          "\"operand_count\":null,\"class\":null,"
                          "\"value\":null},"
                          "\"2\":{\"type\":\"expression node\","
                          "\"kind\":\"apply\",\"operator\":1,"
                          "\"operand_count\":2,\"class\":null,"
                          "\"value\":null,\"operands\":{}}}}") == 0);

    D_TEST_REQUIRE(d_internal_write(type,
                                    &term,
                                    D_DESC_LAYERS_ALL,
                                    3u,
                                    2u) == 0);
    D_TEST_REQUIRE( (strstr(dj_internal_json,
                            "\"2\":{\"type\"") != NULL) &&
                    (strstr(dj_internal_json,
                            "operands") == NULL) );

    // the third fact is the last
    d_desc_sink_init(&sink,
                     &STOPS,
                     &count);
    D_TEST_REQUIRE(d_desc_run_facts(&sink,
                                    type,
                                    &term) == 1);
    D_TEST_REQUIRE(count == 3u);

    return true;
#else
    D_TEST_SKIP(D_TESTS_DESCRIBE_NO_FACTS);
#endif  // D_TESTS_DESCRIBE_FACTS
}

/*
d_tests_describe_wrong
  What a debugger may be shown: an object gone wrong.
  Tests the following:
  - an application whose children begin inside the term's arguments and end
    past them gives those that are there, and one whose children begin past
    them gives none
  - a root past the nodes is none
  - a kind with no name is null
*/
bool
d_tests_describe_wrong(void)
{
#if (D_TESTS_DESCRIBE_FACTS == 1)
    const struct dj_desc_type* const type     = D_DESC_OF(dj_parse_expr_term);
    struct dj_parse_expr_node        nodes[4] = {0};
    uint32_t                         args[2]  = {0};
    struct dj_parse_expr_term        term     = {0};

    d_internal_lacking(&term,
                       nodes,
                       args);
    nodes[2].first = 1u;
    nodes[2].count = 0xFFFFFFFFu;
    term.root      = 3u;
    D_TEST_REQUIRE(d_internal_write(type,
                                    &term,
                                    D_DESC_LAYERS_ALL,
                                    3u,
                                    8u) == 0);
    D_TEST_REQUIRE( (strstr(dj_internal_json,
                            "\"operands\":{\"0\":1}") != NULL) &&
                    (strstr(dj_internal_json,
                            "\"root\":null,") != NULL) );

    nodes[0].kind  = 200u;
    nodes[2].first = 2u;
    D_TEST_REQUIRE(d_internal_write(type,
                                    &term,
                                    D_DESC_LAYERS_ALL,
                                    3u,
                                    8u) == 0);
    D_TEST_REQUIRE( (strstr(dj_internal_json,
                            "\"operands\":{}") != NULL) &&
                    (strstr(dj_internal_json,
                            "\"kind\":null,") != NULL) );

    return true;
#else
    D_TEST_SKIP(D_TESTS_DESCRIBE_NO_FACTS);
#endif  // D_TESTS_DESCRIBE_FACTS
}

/*
d_tests_describe_parsed
  The core's own work, described.
  Tests the following:
  - a signature built and sealed by the core's calls
  - the term it reads `x +` as, its hole counted, its operands in order
*/
bool
d_tests_describe_parsed(void)
{
#if ( (D_TESTS_DESCRIBE_FACTS == 1) &&                                        \
      (D_INTERNAL_PARSE_EXPR_HEAP == 1) )
    const struct dj_parse_expr_token  tokens[2] =
    {
        { 9u, 0u, 0u, 1u, 7u },
        { 6u, 0u, 2u, 1u, 0u }
    };
    struct dj_parse_expr_signature    signature = {0};
    struct dj_parse_expr_term         term      = {0};
    struct dj_parse_expr_source       source    = {0};
    struct dj_parse_expr_array_source state     = {0};
    struct dj_parse_expr_result       result    = {0};

    d_parse_expr_signature_init_heap(&signature);
    D_TEST_REQUIRE( (d_parse_expr_define_atom(&signature,
                                              9u,
                                              0u))   &&
                    (d_parse_expr_define_op(&signature,
                                            1u,
                                            D_PARSE_EXPR_FORM_INFIX,
                                            50,
                                            D_PARSE_EXPR_ASSOC_LEFT,
                                            0u,
                                            "+"))    &&
                    (d_parse_expr_define_token(&signature,
                                               6u,
                                               D_PARSE_EXPR_OPERATOR,
                                               1u,
                                               0u))  &&
                    (d_parse_expr_signature_seal(&signature,
                                                 NULL)) );
    D_TEST_REQUIRE(d_internal_write(D_DESC_OF(dj_parse_expr_signature),
                                    &signature,
                                    D_DESC_LAYERS_ALL,
                                    3u,
                                    8u) == 0);
    D_TEST_REQUIRE( (strstr(dj_internal_json,
                            "\"sealed\":true,\"operator_count\":1,"
                            "\"role_count\":2,") != NULL)  &&
                    (strstr(dj_internal_json,
                            "\"id\":1,\"spelling\":\"+\",\"form\":"
                            "\"infix\",") != NULL)         &&
                    (strstr(dj_internal_json,
                            "\"class\":6,\"position\":\"operator\","
                            "\"kind\":\"operator\",\"operator\":1,") != NULL) );

    d_parse_expr_term_init_heap(&term);
    d_parse_expr_source_array(&source,
                              &state,
                              tokens,
                              2u,
                              3u);
    D_TEST_REQUIRE(d_parse_expr_parse(&signature,
                                      &source,
                                      NULL,
                                      &term,
                                      NULL,
                                      &result) == D_PARSE_EXPR_ERROR);
    D_TEST_REQUIRE(d_internal_write(D_DESC_OF(dj_parse_expr_term),
                                    &term,
                                    D_DESC_LAYERS_ALL,
                                    3u,
                                    8u) == 0);
    D_TEST_REQUIRE( (strstr(dj_internal_json,
                            "\"node_count\":3,\"depth\":2,\"root\":2,"
                            "\"holes\":1,") != NULL)              &&
                    (strstr(dj_internal_json,
                            "\"class\":9,\"value\":7,") != NULL)  &&
                    (strstr(dj_internal_json,
                            "\"operands\":{\"0\":0,\"1\":1}") != NULL) );

    d_parse_expr_term_release(&term);
    d_parse_expr_signature_release(&signature);

    return true;
#else
    D_TEST_SKIP("the descriptions' facts, desc's machines or the core's heap "
                "are compiled out (D_CFG_PARSE_EXPR_DESCRIBE, "
                "D_CFG_PARSE_EXPR_HEAP or a knob of desc's)");
#endif  // D_TESTS_DESCRIBE_FACTS && D_INTERNAL_PARSE_EXPR_HEAP
}
