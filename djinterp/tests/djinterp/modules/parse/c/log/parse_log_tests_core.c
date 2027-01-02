/*******************************************************************************
* djinterp [parse]                                        parse_log_tests_core.c
*
*   The log suite's core block: what the machine and the program report, each a
* row of parse.core's table (D_PARSE_CORE_CODES) and its facts, as a sink holds
* it: the text, the domain and the code, and each fact by its name.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/log/parse_log_tests_core.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.29
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./parse_log_tests.h"  // corresponding header
// djinterp
#include "../../../../../../inc/djinterp/modules/parse/c/machine.h"  // machine
#include "../../../../../../inc/djinterp/modules/parse/c/program.h"  // program


//==============================================================================
// FIXTURES
//==============================================================================

// D_TESTS_PARSE_CORE_CARRIED
//   constant: 1 where a sink holds a diagnostic's text and its facts, and the
// build has the program (a 64-bit integer).
#if ( (D_INTERNAL_PARSE_DIAG_TEXT == 1)   &&                                  \
      (D_INTERNAL_PARSE_DIAG_FACTS == 1)  &&                                  \
      defined(INT64_MAX) )
    #define D_TESTS_PARSE_CORE_CARRIED  1
#else
    #define D_TESTS_PARSE_CORE_CARRIED  0
#endif

// D_TESTS_PARSE_CORE_NOT_CARRIED
//   constant: what a test says it skipped for.
#define D_TESTS_PARSE_CORE_NOT_CARRIED                                        \
    "a sink's text and facts are read here "                                  \
    "(D_CFG_PARSE_DIAG_TEXT or D_CFG_PARSE_DIAG_FACTS is 0)"

#if (D_TESTS_PARSE_CORE_CARRIED == 1)

// dj_tests_parse_core_sink
//   struct: a sink, and room for what one test reports into it.
struct dj_tests_parse_core_sink
{
    struct dj_parse_diag_sink  sink;
    struct dj_parse_diagnostic items[12];
    char                       text[2048];
    char                       facts[2048];
};

/**
 * @brief An empty sink over its own room, which carries text and facts.
 *
 * @param[out] _s  the sink.
 */
static void
d_internal_core_sink(
    struct dj_tests_parse_core_sink* _s
)
{
    memset(_s,
           0,
           sizeof(*_s));
    d_parse_diag_sink_init(&_s->sink,
                           _s->items,
                           12u,
                           _s->text,
                           (uint32_t)sizeof(_s->text));
    d_parse_diag_sink_facts(&_s->sink,
                            _s->facts,
                            (uint32_t)sizeof(_s->facts));

    return;
}

/**
 * @brief Whether a sink's diagnostic is of a domain and a code, with a text;
 *        prints it when not.
 *
 * @param[in] _s       the sink.
 * @param[in] _index   which diagnostic, from 0.
 * @param[in] _domain  the domain expected.
 * @param[in] _code    the code expected.
 * @param[in] _text    the text expected.
 * @return true when it is, false otherwise.
 */
static bool
d_internal_core_said(
    const struct dj_tests_parse_core_sink* _s,
    uint32_t                               _index,
    unsigned                               _domain,
    int                                    _code,
    const char*                            _text
)
{
    const struct dj_parse_diagnostic* const d    = d_parse_diag_at(&_s->sink,
                                                                   _index);
    const char* const                       text =
        d_parse_diag_message(&_s->sink,
                             d);

    // all three, and an error
    if ( (d)                                               &&
         (d->severity == (uint8_t)D_PARSE_SEVERITY_ERROR)  &&
         (d->domain == (uint16_t)_domain)                  &&
         (d->code == (uint16_t)_code)                      &&
         (strcmp(text,
                 _text) == 0) )
    {
        return true;
    }

    printf("      diagnostic %lu: [%s]\n      expected:     [%s]\n",
           (unsigned long)_index,
           text,
           _text);

    return false;
}

/**
 * @brief Whether a sink's diagnostic has an integer fact of a value.
 *
 * @param[in] _s      the sink.
 * @param[in] _index  which diagnostic, from 0.
 * @param[in] _name   the fact's name.
 * @param[in] _value  the value expected.
 * @return true when it has, false otherwise.
 */
static bool
d_internal_core_integer(
    const struct dj_tests_parse_core_sink* _s,
    uint32_t                               _index,
    const char*                            _name,
    long                                   _value
)
{
    const struct dj_parse_diag_fact expected =
        d_parse_diag_fact_signed(_name,
                                 _value);
    struct dj_parse_diag_fact       fact = {0};

    return ( (d_parse_diag_fact_find(&_s->sink,
                                     d_parse_diag_at(&_s->sink,
                                                     _index),
                                     _name,
                                     &fact) >= 0)  &&
             (fact.kind == expected.kind)          &&
             (fact.low == expected.low)            &&
             (fact.high == expected.high)          &&
             (fact.negative == expected.negative) );
}

/**
 * @brief Whether a sink's diagnostic has a text fact of a value.
 *
 * @param[in] _s      the sink.
 * @param[in] _index  which diagnostic, from 0.
 * @param[in] _name   the fact's name.
 * @param[in] _value  the text expected.
 * @return true when it has, false otherwise.
 */
static bool
d_internal_core_text(
    const struct dj_tests_parse_core_sink* _s,
    uint32_t                               _index,
    const char*                            _name,
    const char*                            _value
)
{
    struct dj_parse_diag_fact fact = {0};

    return ( (d_parse_diag_fact_find(&_s->sink,
                                     d_parse_diag_at(&_s->sink,
                                                     _index),
                                     _name,
                                     &fact) >= 0)            &&
             (fact.kind == (uint8_t)D_PARSE_DIAG_FACT_TEXT)  &&
             (strcmp(fact.text,
                     _value) == 0) );
}

/**
 * @brief An operator that does nothing.
 *
 * @param[in,out] _machine  unused.
 * @param[in,out] _ctx      unused.
 */
static void
d_internal_core_nothing(
    struct dj_parse_machine* _machine,
    void*                    _ctx
)
{
    (void)_machine;
    (void)_ctx;

    return;
}

// D_TESTS_PARSE_CORE_FAMILY
//   constant: the operator family of the tests' registry.
#define D_TESTS_PARSE_CORE_FAMILY  9u

// dj_tests_parse_core_ops
//   struct: a registry of two operators, 0 and 1.
struct dj_tests_parse_core_ops
{
    struct dj_parse_op_set set;
    struct dj_parse_op     ops[2];
};

/**
 * @brief Fills the registry.
 *
 * @param[out] _o  the registry.
 * @return true when both operators were registered, false otherwise.
 */
static bool
d_internal_core_ops(
    struct dj_tests_parse_core_ops* _o
)
{
    d_parse_op_set_init(&_o->set,
                        (uint16_t)D_TESTS_PARSE_CORE_FAMILY,
                        _o->ops,
                        2u);

    return ( (d_parse_op_set_def(&_o->set,
                                 0,
                                 "none",
                                 d_internal_core_nothing,
                                 NULL) == 0) &&
             (d_parse_op_set_def(&_o->set,
                                 1,
                                 "one",
                                 d_internal_core_nothing,
                                 NULL) == 0) );
}

#endif  // D_TESTS_PARSE_CORE_CARRIED

#if ( (D_TESTS_PARSE_CORE_CARRIED == 1) &&                                    \
      (D_INTERNAL_PARSE_PROGRAM_TRANSPORT == 1) )

// D_TESTS_PARSE_CORE_HEADER
//   constant: a written program's header, in bytes.
#define D_TESTS_PARSE_CORE_HEADER  32u

// D_TESTS_PARSE_CORE_SIZE
//   constant: the size of the program d_internal_core_written writes: the
// header, two pool entries of eight bytes, and the pool's four.
#define D_TESTS_PARSE_CORE_SIZE    (D_TESTS_PARSE_CORE_HEADER + 16u + 4u)

/**
 * @brief Writes a 32-bit number, its least byte first, as a program is written.
 *
 * @param[out] _out    where.
 * @param[in]  _value  the number.
 */
static void
d_internal_core_put(
    unsigned char* _out,
    uint32_t       _value
)
{
    // the least byte first
    for (uint32_t i = 0u; i < 4u; ++i)
    {
        _out[i] = (unsigned char)((_value >> (i * 8u)) & 0xFFu);
    }

    return;
}

/**
 * @brief Writes a program of no instructions, whose pool has two entries over
 *        four bytes, "ab" and "cd".
 *
 * @param[out] _out  its bytes.
 */
static void
d_internal_core_written(
    unsigned char _out[D_TESTS_PARSE_CORE_SIZE]
)
{
    static const uint32_t WORDS[12] =
    {
        0x4A505247u,  // the magic
        1u,           // the format
        D_TESTS_PARSE_CORE_FAMILY,
        0u,           // the entry point
        0u,           // no instructions
        2u,           // two entries
        4u,           // four bytes
        0u,           // reserved
        0u,           // "ab"
        2u,
        2u,           // "cd"
        2u
    };

    // the words, then the pool
    for (size_t i = 0u; i < 12u; ++i)
    {
        d_internal_core_put(_out + (i * 4u),
                            WORDS[i]);
    }

    memcpy(_out + 48u,
           "abcd",
           4u);

    return;
}

#endif  // D_TESTS_PARSE_CORE_CARRIED && D_INTERNAL_PARSE_PROGRAM_TRANSPORT


//==============================================================================
// TESTS
//==============================================================================

/*
d_tests_parse_core_machine
  What a halted machine reports.
  Tests the following:
  - a run past its step limit: the limit
  - an opcode with no operator: the opcode, a negative one too, and the step
  - a core code failed with no facts, in its row's plain words; and a family's
    own words, stored as they are, with no facts
*/
bool
d_tests_parse_core_machine(void)
{
#if (D_TESTS_PARSE_CORE_CARRIED == 1)
    struct dj_tests_parse_core_sink s       = {0};
    struct dj_tests_parse_core_ops  o       = {0};
    struct dj_parse_machine         machine = {0};

    d_internal_core_sink(&s);
    D_TEST_REQUIRE(d_internal_core_ops(&o));

    // three steps of two
    d_parse_machine_init(&machine,
                         &s.sink);
    machine.step_limit = 2L;
    D_TEST_REQUIRE(d_parse_op_set_dispatch(&machine,
                                           &o.set,
                                           0) == 1);
    D_TEST_REQUIRE(d_parse_op_set_dispatch(&machine,
                                           &o.set,
                                           1) == 1);
    D_TEST_REQUIRE(d_parse_op_set_dispatch(&machine,
                                           &o.set,
                                           0) == 0);
    D_TEST_REQUIRE( (machine.halted == 1) &&
                    (machine.ok == 0) );
    D_TEST_REQUIRE(d_internal_core_said(
        &s,
        0u,
        D_PARSE_DIAG_DOMAIN_MACHINE,
        D_PARSE_DIAG_STEP_LIMIT,
        "the run passed its step limit of 2"));
    D_TEST_REQUIRE(d_internal_core_integer(&s,
                                           0u,
                                           "limit",
                                           2L));

    // the second step's operator, then the first's
    d_parse_machine_init(&machine,
                         &s.sink);
    D_TEST_REQUIRE(d_parse_op_set_dispatch(&machine,
                                           &o.set,
                                           0) == 1);
    D_TEST_REQUIRE(d_parse_op_set_dispatch(&machine,
                                           &o.set,
                                           7) == 0);
    D_TEST_REQUIRE(d_internal_core_said(
        &s,
        1u,
        D_PARSE_DIAG_DOMAIN_MACHINE,
        D_PARSE_DIAG_UNKNOWN_OP,
        "no operator is registered for opcode 7, at step 2"));
    D_TEST_REQUIRE(d_internal_core_integer(&s,
                                           1u,
                                           "op",
                                           7L));
    D_TEST_REQUIRE(d_internal_core_integer(&s,
                                           1u,
                                           "step",
                                           2L));

    d_parse_machine_init(&machine,
                         &s.sink);
    D_TEST_REQUIRE(d_parse_op_set_dispatch(&machine,
                                           &o.set,
                                           -3) == 0);
    D_TEST_REQUIRE(d_internal_core_said(
        &s,
        2u,
        D_PARSE_DIAG_DOMAIN_MACHINE,
        D_PARSE_DIAG_UNKNOWN_OP,
        "no operator is registered for opcode -3, at step 1"));

    // no facts, and a family's own words
    d_parse_machine_init(&machine,
                         &s.sink);
    d_parse_machine_fail_core(&machine,
                              (uint16_t)D_PARSE_DIAG_UNKNOWN_OP,
                              d_parse_span_unknown(),
                              NULL,
                              0u);
    D_TEST_REQUIRE(machine.halted == 1);
    D_TEST_REQUIRE(d_internal_core_said(
        &s,
        3u,
        D_PARSE_DIAG_DOMAIN_MACHINE,
        D_PARSE_DIAG_UNKNOWN_OP,
        "no operator is registered for an opcode"));

    d_parse_machine_fail(&machine,
                         (uint16_t)D_PARSE_DIAG_DOMAIN_USER,
                         5u,
                         d_parse_span_unknown(),
                         "{a family's} own");
    D_TEST_REQUIRE(d_internal_core_said(&s,
                                        4u,
                                        D_PARSE_DIAG_DOMAIN_USER,
                                        5,
                                        "{a family's} own"));
    D_TEST_REQUIRE(d_parse_diag_at(&s.sink,
                                   4u)->fact_count == 0u);

    // a machine with no sink halts all the same, and none at all is let be
    d_parse_machine_init(&machine,
                         NULL);
    D_TEST_REQUIRE(d_parse_op_set_dispatch(&machine,
                                           &o.set,
                                           7) == 0);
    D_TEST_REQUIRE(machine.halted == 1);
    d_parse_machine_fail_core(NULL,
                              (uint16_t)D_PARSE_DIAG_UNKNOWN_OP,
                              d_parse_span_unknown(),
                              NULL,
                              0u);

    return true;
#else
    D_TEST_SKIP(D_TESTS_PARSE_CORE_NOT_CARRIED);
#endif  // D_TESTS_PARSE_CORE_CARRIED
}

/*
d_tests_parse_core_verify
  What a program's verification reports.
  Tests the following:
  - a program of another family than the registry's: both families
  - an entry point past the last instruction: where it is
  - an opcode the registry has no operator for: the opcode, and its pc, 0 too
  - operands: a target outside the program, each side of it; a class that is
    none; a pool entry that is not there; a name that is no string
  - the span of an instruction's problem is the instruction
*/
bool
d_tests_parse_core_verify(void)
{
#if (D_TESTS_PARSE_CORE_CARRIED == 1)
    static const struct dj_parse_op_shape SHAPES[2] =
    {
        { (uint8_t)D_PARSE_OPERAND_TARGET, (uint8_t)D_PARSE_OPERAND_CHARSET },
        { (uint8_t)D_PARSE_OPERAND_NAME,   (uint8_t)D_PARSE_OPERAND_BLOB }
    };
    struct dj_tests_parse_core_sink s          = {0};
    struct dj_tests_parse_core_ops  o          = {0};
    struct dj_parse_instr           code[4]    = {0};
    char                            bytes[64]  = {0};
    struct dj_parse_pool_entry      entries[4] = {0};
    struct dj_parse_program         program    = {0};

    D_TEST_REQUIRE(d_internal_core_ops(&o));

    // the family, the entry point and the opcode
    d_internal_core_sink(&s);
    d_parse_program_init(&program,
                         4u,
                         code,
                         4u);
    D_TEST_REQUIRE(d_parse_program_emit(&program,
                                        6,
                                        0,
                                        0) == 0);
    program.entry = 3u;
    D_TEST_REQUIRE(d_parse_program_verify(&program,
                                          &o.set,
                                          NULL,
                                          0u,
                                          &s.sink) != 0);
    D_TEST_REQUIRE(s.sink.count == 3u);
    D_TEST_REQUIRE(d_internal_core_said(
        &s,
        0u,
        D_PARSE_DIAG_DOMAIN_PROGRAM,
        D_PARSE_DIAG_FAMILY_MISMATCH,
        "the program is written for operator family 4, and the registry reads "
        "family 9"));
    D_TEST_REQUIRE(d_internal_core_integer(&s,
                                           0u,
                                           "reads",
                                           9L));
    D_TEST_REQUIRE(d_internal_core_said(
        &s,
        1u,
        D_PARSE_DIAG_DOMAIN_PROGRAM,
        D_PARSE_DIAG_BAD_TARGET,
        "the entry point, 3, is outside the program"));
    D_TEST_REQUIRE(d_internal_core_said(
        &s,
        2u,
        D_PARSE_DIAG_DOMAIN_PROGRAM,
        D_PARSE_DIAG_UNKNOWN_OP,
        "no operator is registered for opcode 6, at pc 0"));
    D_TEST_REQUIRE(d_internal_core_integer(&s,
                                           2u,
                                           "pc",
                                           0L));

    // the operands, two instructions of two each
    d_internal_core_sink(&s);
    d_parse_program_init(&program,
                         (uint16_t)D_TESTS_PARSE_CORE_FAMILY,
                         code,
                         4u);
    d_parse_pool_init(&program.pool,
                      bytes,
                      (uint32_t)sizeof(bytes),
                      entries,
                      4u);
    D_TEST_REQUIRE(d_parse_pool_intern(&program.pool,
                                       "no string",
                                       9u) == 0u);
    D_TEST_REQUIRE(d_parse_program_emit(&program,
                                        0,
                                        9,
                                        0) == 0);
    D_TEST_REQUIRE(d_parse_program_emit(&program,
                                        1,
                                        0,
                                        5) == 1);
    D_TEST_REQUIRE(d_parse_program_emit(&program,
                                        0,
                                        -1,
                                        0) == 2);
    D_TEST_REQUIRE(d_parse_program_verify(&program,
                                          &o.set,
                                          SHAPES,
                                          2u,
                                          &s.sink) != 0);
    D_TEST_REQUIRE(s.sink.count == 6u);
    D_TEST_REQUIRE(d_internal_core_said(
        &s,
        0u,
        D_PARSE_DIAG_DOMAIN_PROGRAM,
        D_PARSE_DIAG_BAD_TARGET,
        "operand a of pc 0 branches to 9, which is outside the program"));
    D_TEST_REQUIRE(d_internal_core_text(&s,
                                        0u,
                                        "operand",
                                        "a"));
    D_TEST_REQUIRE(d_internal_core_integer(&s,
                                           0u,
                                           "target",
                                           9L));
    D_TEST_REQUIRE(d_internal_core_said(
        &s,
        1u,
        D_PARSE_DIAG_DOMAIN_PROGRAM,
        D_PARSE_DIAG_BAD_OPERAND,
        "operand b of pc 0 is 0, which names no character class"));
    D_TEST_REQUIRE(d_internal_core_text(&s,
                                        1u,
                                        "wants",
                                        "character class"));
    D_TEST_REQUIRE(d_internal_core_said(
        &s,
        2u,
        D_PARSE_DIAG_DOMAIN_PROGRAM,
        D_PARSE_DIAG_BAD_OPERAND,
        "operand a of pc 1 is 0, which names no string"));
    D_TEST_REQUIRE(d_internal_core_said(
        &s,
        3u,
        D_PARSE_DIAG_DOMAIN_PROGRAM,
        D_PARSE_DIAG_BAD_OPERAND,
        "operand b of pc 1 is 5, which names no pool entry"));
    D_TEST_REQUIRE(d_internal_core_said(
        &s,
        4u,
        D_PARSE_DIAG_DOMAIN_PROGRAM,
        D_PARSE_DIAG_BAD_TARGET,
        "operand a of pc 2 branches to -1, which is outside the program"));
    D_TEST_REQUIRE(d_internal_core_integer(&s,
                                           4u,
                                           "target",
                                           -1L));
    D_TEST_REQUIRE( (d_parse_diag_at(&s.sink,
                                     4u)->span.offset == 2u) &&
                    (d_parse_diag_at(&s.sink,
                                     4u)->span.length == 1u) );

    return true;
#else
    D_TEST_SKIP(D_TESTS_PARSE_CORE_NOT_CARRIED);
#endif  // D_TESTS_PARSE_CORE_CARRIED
}

/*
d_tests_parse_core_read
  What reading a written program reports.
  Tests the following:
  - a buffer with less than a header, and one with less than its header
    counts, past 32 bits too: what it holds, and what the program takes
  - a buffer that is no program, or of another format, or whose family is past
    16 bits
  - a pool entry outside the pool, an empty one, and one that repeats another,
    which would stand under an index of its own: each refused, and the program
    left empty; and so an opcode past 16 bits, which would run as another
  - the buffer as it was written, read whole
  - where the program or its pool has no heap: that it needs one
*/
bool
d_tests_parse_core_read(void)
{
#if ( (D_TESTS_PARSE_CORE_CARRIED == 1) &&                                    \
      (D_INTERNAL_PARSE_PROGRAM_TRANSPORT == 1) )
    struct dj_tests_parse_core_sink s           = {0};
    struct dj_parse_program         program     = {0};
    unsigned char                   written[D_TESTS_PARSE_CORE_SIZE] = {0};

    // the header, whatever the build's heap
    d_internal_core_sink(&s);
    d_internal_core_written(written);
    D_TEST_REQUIRE(d_parse_program_read(&program,
                                        written,
                                        3u,
                                        &s.sink) != 0);
    D_TEST_REQUIRE(d_internal_core_said(
        &s,
        0u,
        D_PARSE_DIAG_DOMAIN_PROGRAM,
        D_PARSE_DIAG_BAD_FORMAT,
        "the buffer holds 3 bytes of the 32 its program takes"));
    D_TEST_REQUIRE(d_internal_core_integer(&s,
                                           0u,
                                           "size",
                                           3L));
    D_TEST_REQUIRE(d_parse_program_read(&program,
                                        written,
                                        51u,
                                        &s.sink) != 0);
    D_TEST_REQUIRE(d_internal_core_said(
        &s,
        1u,
        D_PARSE_DIAG_DOMAIN_PROGRAM,
        D_PARSE_DIAG_BAD_FORMAT,
        "the buffer holds 51 bytes of the 52 its program takes"));

    d_internal_core_put(written + 16u,
                        0xFFFFFFFFu);
    D_TEST_REQUIRE(d_parse_program_read(&program,
                                        written,
                                        sizeof(written),
                                        &s.sink) != 0);
    D_TEST_REQUIRE(d_internal_core_said(
        &s,
        2u,
        D_PARSE_DIAG_DOMAIN_PROGRAM,
        D_PARSE_DIAG_BAD_FORMAT,
        "the buffer holds 52 bytes of the 51539607592 its program takes"));

    d_internal_core_written(written);
    d_internal_core_put(written + 4u,
                        2u);
    D_TEST_REQUIRE(d_parse_program_read(&program,
                                        written,
                                        sizeof(written),
                                        &s.sink) != 0);
    D_TEST_REQUIRE(d_internal_core_said(
        &s,
        3u,
        D_PARSE_DIAG_DOMAIN_PROGRAM,
        D_PARSE_DIAG_BAD_FORMAT,
        "the buffer is not a program of a known format"));
    D_TEST_REQUIRE(d_parse_diag_at(&s.sink,
                                   3u)->fact_count == 0u);

    // a family past 16 bits, whose low 16 are the registry's
    d_internal_core_written(written);
    d_internal_core_put(written + 8u,
                        0x10000u + D_TESTS_PARSE_CORE_FAMILY);
    D_TEST_REQUIRE(d_parse_program_read(&program,
                                        written,
                                        sizeof(written),
                                        &s.sink) != 0);
    D_TEST_REQUIRE(d_internal_core_said(
        &s,
        4u,
        D_PARSE_DIAG_DOMAIN_PROGRAM,
        D_PARSE_DIAG_BAD_FORMAT,
        "the buffer is not a program of a known format"));

    d_internal_core_written(written);

    #if ( (D_INTERNAL_PARSE_PROGRAM_HEAP == 1) &&                             \
          (D_INTERNAL_PARSE_POOL_HEAP == 1) )

    // the second entry: past the pool's end, empty, and the first again
    d_internal_core_put(written + 44u,
                        3u);
    D_TEST_REQUIRE(d_parse_program_read(&program,
                                        written,
                                        sizeof(written),
                                        &s.sink) != 0);
    D_TEST_REQUIRE(d_internal_core_said(
        &s,
        5u,
        D_PARSE_DIAG_DOMAIN_PROGRAM,
        D_PARSE_DIAG_BAD_FORMAT,
        "pool entry 1 is outside the pool"));
    D_TEST_REQUIRE( (program.count == 0u) &&
                    (program.pool.count == 0u) );
    d_internal_core_put(written + 44u,
                        0u);
    D_TEST_REQUIRE(d_parse_program_read(&program,
                                        written,
                                        sizeof(written),
                                        &s.sink) != 0);
    D_TEST_REQUIRE(d_internal_core_said(
        &s,
        6u,
        D_PARSE_DIAG_DOMAIN_PROGRAM,
        D_PARSE_DIAG_BAD_FORMAT,
        "pool entry 1 is empty"));
    d_internal_core_put(written + 40u,
                        0u);
    d_internal_core_put(written + 44u,
                        2u);
    D_TEST_REQUIRE(d_parse_program_read(&program,
                                        written,
                                        sizeof(written),
                                        &s.sink) != 0);
    D_TEST_REQUIRE(d_internal_core_said(
        &s,
        7u,
        D_PARSE_DIAG_DOMAIN_PROGRAM,
        D_PARSE_DIAG_BAD_FORMAT,
        "pool entry 1 is a repeat of another"));
    D_TEST_REQUIRE(d_internal_core_text(&s,
                                        7u,
                                        "fault",
                                        "a repeat of another"));

    // one instruction and no pool, its opcode past 16 bits
    d_internal_core_put(written + 16u,
                        1u);
    d_internal_core_put(written + 20u,
                        0u);
    d_internal_core_put(written + 24u,
                        0u);
    d_internal_core_put(written + D_TESTS_PARSE_CORE_HEADER,
                        0x10005u);
    D_TEST_REQUIRE(d_parse_program_read(&program,
                                        written,
                                        sizeof(written),
                                        &s.sink) != 0);
    D_TEST_REQUIRE(d_internal_core_said(
        &s,
        8u,
        D_PARSE_DIAG_DOMAIN_PROGRAM,
        D_PARSE_DIAG_UNKNOWN_OP,
        "no operator is registered for opcode 65541, at pc 0"));
    D_TEST_REQUIRE( (program.count == 0u) &&
                    (program.pool.count == 0u) );

    // as it was written
    d_internal_core_written(written);
    D_TEST_REQUIRE(d_parse_program_read(&program,
                                        written,
                                        sizeof(written),
                                        &s.sink) == 0);
    D_TEST_REQUIRE(s.sink.count == 9u);
    D_TEST_REQUIRE( (program.family == D_TESTS_PARSE_CORE_FAMILY) &&
                    (program.pool.count == 2u) );
    d_parse_program_release(&program);

    #else

    // the program first; with it, its pool
    D_TEST_REQUIRE(d_parse_program_read(&program,
                                        written,
                                        sizeof(written),
                                        &s.sink) != 0);
    D_TEST_REQUIRE(d_internal_core_said(
        &s,
        5u,
        D_PARSE_DIAG_DOMAIN_PROGRAM,
        D_PARSE_DIAG_CAPACITY,
        (D_INTERNAL_PARSE_PROGRAM_HEAP == 1)
        ? "a pool is read into the heap, which this build leaves out"
        : "a program is read into the heap, which this build leaves out"));

    #endif  // the heap

    return true;
#else
    D_TEST_SKIP("nothing here writes or reads a program, or a sink's text and "
                "facts (D_CFG_PARSE_PROGRAM_TRANSPORT, D_CFG_PARSE_DIAG_TEXT "
                "or D_CFG_PARSE_DIAG_FACTS is 0)");
#endif  // D_TESTS_PARSE_CORE_CARRIED && D_INTERNAL_PARSE_PROGRAM_TRANSPORT
}
