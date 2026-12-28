/*******************************************************************************
* djinterp [parse]                                               parse_c_tests.c
*
* The parse substrate's C suite: the diagnostic channel, the machine and its
* registry, the instruction stream, the source and its reader, and character
* sets, each through the C API alone.
*   Every section runs on storage it declares, so each holds in every
* configuration, including one with no allocator at all. The sections whose
* subject a knob removes - the transport format - are defined and listed under
* that knob, and no section carries a conditional inside its body.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/parse_c_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.21
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./parse_c_tests.h"  // corresponding header
// std
#include <stdbool.h>  // bool, true, false
#include <stddef.h>   // size_t, NULL
#include <stdio.h>    // snprintf
#include <string.h>   // memset, strcmp, strlen, strncmp
// djinterp
#include "../../../../../inc/djinterp/modules/parse/c/charset.h"     // dj_parse_charset
#include "../../../../../inc/djinterp/modules/parse/c/diagnostic.h"  // the sink
#include "../../../../../inc/djinterp/modules/parse/c/machine.h"     // machine, op_set
#include "../../../../../inc/djinterp/modules/parse/c/program.h"     // program, verify
#include "../../../../../inc/djinterp/modules/parse/c/source/source_reader.h"  // sources, readers
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t, uint16_t,


                                                     // uint32_t, uint64_t

// tests
#include "./tests_text.h"  // d_tests_parse_text_is

// TOY_FAMILY
//   constant: the identifier of the throwaway opcode space these sections use.
static const uint16_t TOY_FAMILY = 9u;

// the toy family's opcodes: one that takes a class, one that branches, and one
// that takes nothing - every operand shape a section needs
enum dj_tests_parse_c_op
{
    OP_SET = 0,
    OP_JUMP,
    OP_HALT,
    OP_COUNT
};

// dj_internal_toy_shapes
//   constant: what each of the toy family's opcodes takes as operands.
static const struct dj_parse_op_shape dj_internal_toy_shapes[OP_COUNT] =
{
    { D_PARSE_OPERAND_CHARSET, D_PARSE_OPERAND_NONE },
    { D_PARSE_OPERAND_TARGET,  D_PARSE_OPERAND_NONE },
    { D_PARSE_OPERAND_NONE,    D_PARSE_OPERAND_NONE }
};

// dj_internal_toy_names
//   constant: what each of the toy family's opcodes is called in a trace.
static const char* const dj_internal_toy_names[OP_COUNT] =
    { "SET", "JUMP", "HALT" };

// dj_tests_parse_c_toy
//   struct: the toy family's registry and one program for it, over storage the
// struct itself carries - so that a section needs no allocator - with where
// the program's parts landed.
struct dj_tests_parse_c_toy
{
    struct dj_parse_instr      code[8];
    char                       bytes[128];
    struct dj_parse_pool_entry entries[8];
    struct dj_parse_op         table[OP_COUNT];
    struct dj_parse_program    program;
    struct dj_parse_op_set     ops;
    uint32_t                   set;
    int32_t                    jump;
    int32_t                    halt;
};

/**
 * @brief Test operator: increments the int its context points at.
 *
 * @param[in,out] _machine  the machine; unused.
 * @param[in,out] _ctx      the count, an int.
 */
static void
d_internal_c_op_count(
    struct dj_parse_machine* _machine,
    void*                    _ctx
)
{
    (void)_machine;

    (*(int*)_ctx)++;

    return;
}

/**
 * @brief Test operator: halts the run successfully.
 *
 * @param[in,out] _machine  the machine, halted.
 * @param[in,out] _ctx      unused.
 */
static void
d_internal_c_op_stop(
    struct dj_parse_machine* _machine,
    void*                    _ctx
)
{
    (void)_ctx;

    d_parse_machine_halt(_machine,
                         1);

    return;
}

/**
 * @brief Test operator: does nothing, for a registry that exists only so a
 *        program has something to be verified against.
 *
 * @param[in,out] _machine  the machine; unused.
 * @param[in,out] _ctx      unused.
 */
static void
d_internal_c_op_nop(
    struct dj_parse_machine* _machine,
    void*                    _ctx
)
{
    (void)_machine;
    (void)_ctx;

    return;
}

/**
 * @brief Binds the toy's storage, defines its three opcodes, and emits its
 *        program: a forward jump over a class test, landing on the halt.
 *
 * @param[out] _toy  the toy, built.
 * @return true when every step held, false otherwise.
 *
 * The jump is emitted with a placeholder and patched once its target is known.
 */
static bool
d_internal_c_toy_build(
    struct dj_tests_parse_c_toy* _toy
)
{
    struct dj_parse_charset digits = { 0 };

    d_parse_program_init(&_toy->program,
                         TOY_FAMILY,
                         _toy->code,
                         8u);
    d_parse_pool_init(&_toy->program.pool,
                      _toy->bytes,
                      (uint32_t)sizeof(_toy->bytes),
                      _toy->entries,
                      8u);
    d_parse_op_set_init(&_toy->ops,
                        TOY_FAMILY,
                        _toy->table,
                        (uint32_t)OP_COUNT);

    // every opcode of the family, under the name a disassembly prints
    for (int code = 0; code < OP_COUNT; code++)
    {
        // a definition that fails fails the build
        if (d_parse_op_set_def(&_toy->ops,
                               code,
                               dj_internal_toy_names[code],
                               d_internal_c_op_nop,
                               NULL) != 0)
        {
            return false;
        }
    }

    // the digit class the program tests
    if (d_parse_charset_parse(&digits,
                              "0-9") != 0)
    {
        return false;
    }

    _toy->set  = d_parse_program_intern_charset(&_toy->program,
                                                &digits);
    _toy->jump = d_parse_program_emit(&_toy->program,
                                      OP_JUMP,
                                      D_PARSE_NO_OPERAND,
                                      D_PARSE_NO_OPERAND);

    (void)d_parse_program_emit(&_toy->program,
                               OP_SET,
                               (int32_t)_toy->set,
                               D_PARSE_NO_OPERAND);

    _toy->halt = d_parse_program_emit(&_toy->program,
                                      OP_HALT,
                                      D_PARSE_NO_OPERAND,
                                      D_PARSE_NO_OPERAND);

    return ( (_toy->set != D_PARSE_POOL_NONE)            &&
             (_toy->halt == 2)                           &&
             (d_parse_program_patch(&_toy->program,
                                    _toy->jump,
                                    _toy->halt,
                                    D_PARSE_KEEP) == 0)  );
}

/*
d_internal_c_diagnostics_tally
  What a sink over caller storage counts.
  Tests the following:
  - a warning alone is not a failure
  - an error is, and failed() answers from the tally
  - release is safe on caller storage
*/
static bool
d_internal_c_diagnostics_tally(void)
{
    struct dj_parse_diagnostic items[4]  = { 0 };
    char                       text[128] = { 0 };
    struct dj_parse_diag_sink  sink      = { 0 };

    d_parse_diag_sink_init(&sink,
                           items,
                           4u,
                           text,
                           (uint32_t)sizeof(text));

    (void)d_parse_diag_emit(&sink,
                            (int)D_PARSE_SEVERITY_WARNING,
                            (uint16_t)D_PARSE_DIAG_DOMAIN_CORE,
                            (uint16_t)1u,
                            d_parse_span_make(3u,
                                              2u),
                            "careful");

    // a warning alone is no failure
    if (d_parse_diag_failed(&sink))
    {
        return false;
    }

    (void)d_parse_diag_emit(&sink,
                            (int)D_PARSE_SEVERITY_ERROR,
                            (uint16_t)D_PARSE_DIAG_DOMAIN_CORE,
                            (uint16_t)2u,
                            d_parse_span_unknown(),
                            "broken");

    const bool failed = (d_parse_diag_failed(&sink) != 0);

    d_parse_diag_sink_release(&sink);

    return failed;
}

/*
d_internal_c_diagnostics_identity
  A diagnostic is identified by its domain and its code together.
  Tests the following:
  - the pair finds a stored condition, and says where it is
  - the same code under another domain is a different condition
  - message text comes back out of the arena by offset
*/
static bool
d_internal_c_diagnostics_identity(void)
{
    struct dj_parse_diagnostic items[4]  = { 0 };
    char                       text[128] = { 0 };
    struct dj_parse_diag_sink  sink      = { 0 };

    d_parse_diag_sink_init(&sink,
                           items,
                           4u,
                           text,
                           (uint32_t)sizeof(text));

    (void)d_parse_diag_emit(&sink,
                            (int)D_PARSE_SEVERITY_WARNING,
                            (uint16_t)D_PARSE_DIAG_DOMAIN_CORE,
                            (uint16_t)1u,
                            d_parse_span_make(3u,
                                              2u),
                            "careful");
    (void)d_parse_diag_emit(&sink,
                            (int)D_PARSE_SEVERITY_ERROR,
                            (uint16_t)D_PARSE_DIAG_DOMAIN_CORE,
                            (uint16_t)2u,
                            d_parse_span_unknown(),
                            "broken");

    return ( (d_parse_diag_find(&sink,
                                (uint16_t)D_PARSE_DIAG_DOMAIN_CORE,
                                (uint16_t)2u,
                                0u) == 1)        &&
             (d_parse_diag_find(&sink,
                                (uint16_t)D_PARSE_DIAG_DOMAIN_MACHINE,
                                (uint16_t)2u,
                                0u) == -1)       &&
             (d_tests_parse_text_is(d_parse_diag_message(&sink,
                                                         d_parse_diag_at(&sink,
                                                                         0u)),
                                    "careful"))  );
}

/*
d_internal_c_diagnostics_render
  How a diagnostic renders as one line.
  Tests the following:
  - each severity has its name, and one outside the enum is "?"
  - a record with a line renders `line:column: severity: message
    [domain/code]`, and one without renders without the position
  - a short buffer is cut and terminated, and the whole length still comes
    back, as snprintf reports it
  - no record renders nothing
*/
static bool
d_internal_c_diagnostics_render(void)
{
    struct dj_parse_diagnostic items[2]  = { 0 };
    char                       text[128] = { 0 };
    char                       line[128] = { 0 };
    char                       want[128] = { 0 };
    char                       cut[8]    = { 0 };
    struct dj_parse_diag_sink  sink      = { 0 };

    d_parse_diag_sink_init(&sink,
                           items,
                           2u,
                           text,
                           (uint32_t)sizeof(text));

    (void)d_parse_diag_emit(&sink,
                            (int)D_PARSE_SEVERITY_WARNING,
                            (uint16_t)D_PARSE_DIAG_DOMAIN_CORE,
                            (uint16_t)7u,
                            d_parse_span_located(0u,
                                                 10u,
                                                 1u,
                                                 3u,
                                                 2u),
                            "careful");
    (void)d_parse_diag_emit(&sink,
                            (int)D_PARSE_SEVERITY_FATAL,
                            (uint16_t)D_PARSE_DIAG_DOMAIN_MACHINE,
                            (uint16_t)9u,
                            d_parse_span_unknown(),
                            "broken");

    const struct dj_parse_diagnostic* const first  = d_parse_diag_at(&sink,
                                                                     0u);
    const struct dj_parse_diagnostic* const second = d_parse_diag_at(&sink,
                                                                     1u);
    const size_t                            length =
        d_parse_diag_format(&sink,
                            first,
                            line,
                            sizeof(line));

    (void)snprintf(want,
                   sizeof(want),
                   "3:2: warning: %s [%u/7]",
                   d_parse_diag_message(&sink,
                                        first),
                   (unsigned)D_PARSE_DIAG_DOMAIN_CORE);

    // the names, and a line with its position
    if ( (strcmp(d_parse_severity_name((int)D_PARSE_SEVERITY_NOTE),
                 "note") != 0)     ||
         (strcmp(d_parse_severity_name((int)D_PARSE_SEVERITY_ERROR),
                 "error") != 0)    ||
         (strcmp(d_parse_severity_name(-1),
                 "?") != 0)        ||
         (strcmp(d_parse_severity_name((int)D_PARSE_SEVERITY_COUNT),
                 "?") != 0)        ||
         (length != strlen(want))  ||
         (strcmp(line,
                 want) != 0)       )
    {
        return false;
    }

    (void)snprintf(want,
                   sizeof(want),
                   "fatal: %s [%u/9]",
                   d_parse_diag_message(&sink,
                                        second),
                   (unsigned)D_PARSE_DIAG_DOMAIN_MACHINE);
    (void)d_parse_diag_format(&sink,
                              second,
                              line,
                              sizeof(line));

    const size_t whole = d_parse_diag_format(&sink,
                                             second,
                                             cut,
                                             sizeof(cut));

    return ( (strcmp(line,
                     want) == 0)                        &&
             (whole == strlen(want))                    &&
             (strlen(cut) == (sizeof(cut) - 1u))        &&
             (strncmp(cut,
                      want,
                      sizeof(cut) - 1u) == 0)           &&
             (d_parse_diag_format(&sink,
                                  NULL,
                                  line,
                                  sizeof(line)) == 0u)  );
}

#if ( (D_INTERNAL_PARSE_DIAG_FORMAT == 1)  &&  \
      (D_INTERNAL_PARSE_DIAG_TEXT == 1)    )
/*
d_internal_c_diagnostics_formatted
  The printf-style emitter, where the build has it and carries text.
  Tests the following:
  - the message is the format with its arguments
  - no format stores a record with no message
  - a message longer than D_PARSE_DIAG_MESSAGE_MAX is cut to one byte less
*/
static bool
d_internal_c_diagnostics_formatted(void)
{
    static char                long_text[D_PARSE_DIAG_MESSAGE_MAX + 16u];
    struct dj_parse_diagnostic items[4] = { 0 };
    static char                text[(2u * D_PARSE_DIAG_MESSAGE_MAX) + 64u];
    struct dj_parse_diag_sink  sink     = { 0 };

    memset(long_text,
           'x',
           sizeof(long_text) - 1u);
    long_text[sizeof(long_text) - 1u] = '\0';
    memset(text,
           0,
           sizeof(text));
    d_parse_diag_sink_init(&sink,
                           items,
                           4u,
                           text,
                           (uint32_t)sizeof(text));

    (void)d_parse_diag_emitf(&sink,
                             (int)D_PARSE_SEVERITY_ERROR,
                             (uint16_t)D_PARSE_DIAG_DOMAIN_CORE,
                             (uint16_t)3u,
                             d_parse_span_unknown(),
                             "%s %d",
                             "rule",
                             42);
    (void)d_parse_diag_emitf(&sink,
                             (int)D_PARSE_SEVERITY_NOTE,
                             (uint16_t)D_PARSE_DIAG_DOMAIN_CORE,
                             (uint16_t)4u,
                             d_parse_span_unknown(),
                             NULL);
    (void)d_parse_diag_emitf(&sink,
                             (int)D_PARSE_SEVERITY_NOTE,
                             (uint16_t)D_PARSE_DIAG_DOMAIN_CORE,
                             (uint16_t)5u,
                             d_parse_span_unknown(),
                             "%s",
                             long_text);

    return ( (sink.count == 3u)                                         &&
             (strcmp(d_parse_diag_message(&sink,
                                          d_parse_diag_at(&sink,
                                                          0u)),
                     "rule 42") == 0)                                   &&
             (d_parse_diag_at(&sink,
                              1u)->message == D_PARSE_DIAG_NO_MESSAGE)  &&
             (strlen(d_parse_diag_message(&sink,
                                          d_parse_diag_at(&sink,
                                                          2u))) ==
              (size_t)(D_PARSE_DIAG_MESSAGE_MAX - 1u))                  );
}
#endif  // D_INTERNAL_PARSE_DIAG_FORMAT && D_INTERNAL_PARSE_DIAG_TEXT

/*
d_internal_c_machine_dispatch
  The substrate, driven from C.
  Tests the following:
  - a C function and a context pointer are the whole of a C operator
  - a driver is a plain loop over the registry, with no switch on opcode
  - the run halts successfully where an operator halts it
*/
static bool
d_internal_c_machine_dispatch(void)
{
    struct dj_parse_op      table[2]  = { 0 };
    struct dj_parse_op_set  ops       = { 0 };
    struct dj_parse_machine machine   = { 0 };
    int                     count     = 0;
    const int               program[] = { 0, 0, 0, 1 };

    d_parse_op_set_init(&ops,
                        TOY_FAMILY,
                        table,
                        2u);
    d_parse_machine_init(&machine,
                         NULL);

    // the counting and stopping operations defined
    if ( (d_parse_op_set_def(&ops,
                             0,
                             "COUNT",
                             d_internal_c_op_count,
                             &count) != 0)          ||
         (d_parse_op_set_def(&ops,
                             1,
                             "STOP",
                             d_internal_c_op_stop,
                             NULL) != 0)            )
    {
        return false;
    }

    // fetch, dispatch, and stop when an operator halts the run
    for (size_t i = 0; i < (D_ARRAY_COUNT(program)); i++)
    {
        // an operator that halts the run stops the loop
        if (!d_parse_op_set_dispatch(&machine,
                                     &ops,
                                     program[i]))
        {
            break;
        }
    }

    return ( (count == 3)      &&
             (machine.halted)  &&
             (machine.ok)      );
}

/*
d_internal_c_machine_faults
  What stops a run that cannot go on.
  Tests the following:
  - an opcode with no operator halts the run and is reported, never a silent
    no-op
  - the step budget stops a program that never halts, and that is reported
*/
static bool
d_internal_c_machine_faults(void)
{
    struct dj_parse_op         table[2]  = { 0 };
    struct dj_parse_op_set     ops       = { 0 };
    struct dj_parse_diagnostic items[4]  = { 0 };
    char                       text[128] = { 0 };
    struct dj_parse_diag_sink  sink      = { 0 };
    struct dj_parse_machine    machine   = { 0 };
    int                        count     = 0;

    d_parse_op_set_init(&ops,
                        TOY_FAMILY,
                        table,
                        2u);
    d_parse_diag_sink_init(&sink,
                           items,
                           4u,
                           text,
                           (uint32_t)sizeof(text));
    d_parse_machine_init(&machine,
                         &sink);

    // opcode 1 has no operator
    if ( (d_parse_op_set_def(&ops,
                             0,
                             "COUNT",
                             d_internal_c_op_count,
                             &count) != 0)  ||
         (d_parse_op_set_dispatch(&machine,
                                  &ops,
                                  1))       ||
         (d_parse_diag_find(&sink,
                            (uint16_t)D_PARSE_DIAG_DOMAIN_MACHINE,
                            (uint16_t)D_PARSE_DIAG_UNKNOWN_OP,
                            0u) < 0) )
    {
        return false;
    }

    d_parse_machine_init(&machine,
                         &sink);
    machine.step_limit = 5L;

    // the operator never halts; the budget must
    while (d_parse_op_set_dispatch(&machine,
                                   &ops,
                                   0))
    {
        continue;
    }

    return ( (!machine.ok)                                             &&
             (d_parse_diag_find(&sink,
                                (uint16_t)D_PARSE_DIAG_DOMAIN_MACHINE,
                                (uint16_t)D_PARSE_DIAG_STEP_LIMIT,
                                0u) >= 0)                              );
}

/*
d_internal_c_program_verify
  The instruction stream, built and checked from C.
  Tests the following:
  - a forward branch is emitted with a placeholder and patched later
  - verification checks operands against the family's shapes
  - it marks the branch's landing site, and no other instruction
*/
static bool
d_internal_c_program_verify(void)
{
    struct dj_tests_parse_c_toy toy = { 0 };

    // the toy built, and its program verified
    if ( (!d_internal_c_toy_build(&toy))                              ||
         (d_parse_program_verify(&toy.program,
                                 &toy.ops,
                                 dj_internal_toy_shapes,
                                 (uint32_t)OP_COUNT,
                                 NULL) != 0)                             )
    {
        return false;
    }

    return ( ((d_parse_program_at(&toy.program,
                                  toy.halt)->flags &
               D_PARSE_INSTR_FLAG_TARGET) != 0u)                        &&
             ((d_parse_program_at(&toy.program,
                                  1)->flags &
               D_PARSE_INSTR_FLAG_TARGET) == 0u)                        );
}

/*
d_internal_c_program_identity
  What makes two operands, and two programs, the same.
  Tests the following:
  - interning is canonical: another spelling of a class is the same entry
  - the digest is stable across verification, which only sets annotations
*/
static bool
d_internal_c_program_identity(void)
{
    struct dj_tests_parse_c_toy toy     = { 0 };
    struct dj_parse_charset     spelled = { 0 };

    // the toy built, and the class interned
    if ( (!d_internal_c_toy_build(&toy))             ||
         (d_parse_charset_parse(&spelled,
                                "0123456789") != 0)  ||
         (d_parse_program_intern_charset(&toy.program,
                                         &spelled) != toy.set) )
    {
        return false;
    }

    const uint64_t digest = d_parse_program_hash(&toy.program);

    return ( (d_parse_program_verify(&toy.program,
                                     &toy.ops,
                                     dj_internal_toy_shapes,
                                     (uint32_t)OP_COUNT,
                                     NULL) == 0)                        &&
             (d_parse_program_hash(&toy.program) == digest)             );
}

/*
d_internal_c_program_reset
  What a reset clears, and what it keeps.
  Tests the following:
  - the count and the entry go to zero, and VERIFIED is cleared
  - the family and the code array stay
  - the program takes instructions again from the first, and verifies
  - a NULL program is ignored
*/
static bool
d_internal_c_program_reset(void)
{
    struct dj_tests_parse_c_toy toy = { 0 };

    // the toy built, and its program verified
    if ( (!d_internal_c_toy_build(&toy))                              ||
         (d_parse_program_verify(&toy.program,
                                 &toy.ops,
                                 dj_internal_toy_shapes,
                                 (uint32_t)OP_COUNT,
                                 NULL) != 0)                             )
    {
        return false;
    }

    d_parse_program_reset(NULL);
    d_parse_program_reset(&toy.program);

    const bool cleared =
        ( (toy.program.count == 0u)                               &&
          (toy.program.entry == 0u)                               &&
          ((toy.program.flags & D_PARSE_PROGRAM_VERIFIED) == 0u)  &&
          (toy.program.family == TOY_FAMILY)                      &&
          (toy.program.code == toy.code)                          );

    const int32_t halt = d_parse_program_emit(&toy.program,
                                              OP_HALT,
                                              D_PARSE_NO_OPERAND,
                                              D_PARSE_NO_OPERAND);

    return ( (cleared)                                               &&
             (halt == 0)                                             &&
             (toy.program.count == 1u)                               &&
             (d_parse_program_verify(&toy.program,
                                     &toy.ops,
                                     dj_internal_toy_shapes,
                                     (uint32_t)OP_COUNT,
                                     NULL) == 0)                     &&
             ((toy.program.flags & D_PARSE_PROGRAM_VERIFIED) != 0u)  );
}

#if (D_INTERNAL_PARSE_PROGRAM_TRANSPORT == 1)
/*
d_internal_c_program_measure
  The transport format, measured.
  Tests the following:
  - a write with no buffer at all reports how many bytes a write needs
  - a write into a buffer of that size writes exactly that many
*/
static bool
d_internal_c_program_measure(void)
{
    struct dj_tests_parse_c_toy toy         = { 0 };
    unsigned char               buffer[512] = { 0 };

    // the toy built
    if (!d_internal_c_toy_build(&toy))
    {
        return false;
    }

    const size_t needed = d_parse_program_write(&toy.program,
                                                NULL,
                                                0u);

    return ( (needed != 0u)                             &&
             (needed <= sizeof(buffer))                 &&
             (d_parse_program_write(&toy.program,
                                    buffer,
                                    needed) == needed)  );
}
#endif  // D_INTERNAL_PARSE_PROGRAM_TRANSPORT

#if ( (D_INTERNAL_PARSE_PROGRAM_TRANSPORT == 1)  &&                            \
      (D_INTERNAL_PARSE_PROGRAM_HEAP == 1) )
/**
 * @brief Writes a 32-bit value into a written program, little-endian.
 *
 * @param[in,out] _at     where it goes.
 * @param[in]     _value  the value.
 */
static void
d_internal_c_put32(
    unsigned char* _at,
    uint32_t       _value
)
{
    _at[0] = (unsigned char)(_value & 0xFFu);
    _at[1] = (unsigned char)((_value >> 8) & 0xFFu);
    _at[2] = (unsigned char)((_value >> 16) & 0xFFu);
    _at[3] = (unsigned char)((_value >> 24) & 0xFFu);

    return;
}

/*
d_internal_c_program_untrusted
  The transport format, read from bytes that lie.
  Tests the following:
  - a written program reads back with the same digest and its name
  - a count of pool entries whose bytes wrap a 32-bit size is refused, and
    so is a count of instructions whose bytes do
  - an entry whose offset and length wrap a 32-bit sum is refused
  - a name whose terminator is gone reads as "", and does not verify
*/
static bool
d_internal_c_program_untrusted(void)
{
    static const struct dj_parse_op_shape named[1] =
        { { D_PARSE_OPERAND_NAME, D_PARSE_OPERAND_NONE } };

    struct dj_tests_parse_c_toy toy         = { 0 };
    struct dj_parse_program     back        = { 0 };
    unsigned char               buffer[128] = { 0 };

    // a program of one instruction, which names a string, by hand: the toy's
    // storage, and none of its instructions
    d_parse_program_init(&toy.program,
                         TOY_FAMILY,
                         toy.code,
                         8u);
    d_parse_pool_init(&toy.program.pool,
                      toy.bytes,
                      (uint32_t)sizeof(toy.bytes),
                      toy.entries,
                      8u);
    d_parse_program_init(&back,
                         TOY_FAMILY,
                         NULL,
                         0u);

    const uint32_t name = d_parse_program_intern_name(&toy.program,
                                                      "name");

    (void)d_parse_program_emit(&toy.program,
                               0,
                               (int32_t)name,
                               D_PARSE_NO_OPERAND);

    // the header's 32 bytes, an instruction's 12, an entry's 8, the name's 5
    const size_t size  = d_parse_program_write(&toy.program,
                                               buffer,
                                               sizeof(buffer));
    const bool   whole =
        ( (size == 57u)                         &&
          (d_parse_program_read(&back,
                                buffer,
                                size,
                                NULL) == 0)     &&
          (d_parse_program_hash(&back) ==
           d_parse_program_hash(&toy.program))  &&
          (strcmp(d_parse_program_name(&back,
                                       name),
                  "name") == 0)                 &&
          (d_parse_program_verify(&back,
                                  NULL,
                                  named,
                                  1u,
                                  NULL) == 0) );

    // 0x20000001 entries of 8 bytes are 8 where a size has 32 bits, and
    // 0x15555557 instructions of 12 are 20
    d_internal_c_put32(buffer + 20,
                       0x20000001u);

    const bool entries = (d_parse_program_read(&back,
                                               buffer,
                                               size,
                                               NULL) != 0);

    d_internal_c_put32(buffer + 20,
                       1u);
    d_internal_c_put32(buffer + 16,
                       0x15555557u);

    const bool code = (d_parse_program_read(&back,
                                            buffer,
                                            size,
                                            NULL) != 0);

    // an entry that starts 16 bytes before the pool, and ends in it
    d_internal_c_put32(buffer + 16,
                       1u);
    d_internal_c_put32(buffer + 44,
                       0xFFFFFFF0u);
    d_internal_c_put32(buffer + 48,
                       0x11u);

    const bool span = (d_parse_program_read(&back,
                                            buffer,
                                            size,
                                            NULL) != 0);

    // the name's terminator, a letter
    d_internal_c_put32(buffer + 44,
                       0u);
    d_internal_c_put32(buffer + 48,
                       5u);
    buffer[56] = (unsigned char)'s';

    const bool open = ( (d_parse_program_read(&back,
                                              buffer,
                                              size,
                                              NULL) == 0)  &&
                        (strcmp(d_parse_program_name(&back,
                                                     name),
                                "") == 0)                  &&
                        (d_parse_program_verify(&back,
                                                NULL,
                                                named,
                                                1u,
                                                NULL) != 0) );

    d_parse_program_release(&back);

    return ( (whole)    &&
             (entries)  &&
             (code)     &&
             (span)     &&
             (open) );
}
#endif  // D_INTERNAL_PARSE_PROGRAM_TRANSPORT && D_INTERNAL_PARSE_PROGRAM_HEAP

/*
d_internal_c_source_lines
  The line index, which a verifier reads without lexing.
  Tests the following:
  - lines counted at each line ending, a final one opening no line; an
    empty source and none at all have none
  - a line found without its ending, a carriage return before it included,
    and an empty line found empty; line 0, a line past the last and one
    after a final line ending not found
  - an offset's line, the end's included - one past the last after a final
    line ending - and none past the end
*/
static bool
d_internal_c_source_lines(void)
{
    struct dj_source source = { 0 };
    struct dj_source empty  = { 0 };
    const char*      text   = NULL;
    size_t           length = 0u;

    d_source_init(&source,
                  "ab\r\ncd\n\nef\n",
                  11u,
                  "t");
    d_source_init(&empty,
                  "",
                  0u,
                  "t");

    const bool counted = ( (d_source_line_count(&source) == 4u)  &&
                           (d_source_line_count(&empty) == 0u)   &&
                           (d_source_line_count(NULL) == 0u) );
    const bool first   = ( (d_source_line_at(&source,
                                             1u,
                                             &text,
                                             &length))  &&
                           (text == source.text)        &&
                           (length == 2u) );
    const bool third   = ( (d_source_line_at(&source,
                                             3u,
                                             &text,
                                             &length))  &&
                           (length == 0u)               &&
                           (d_source_line_at(&source,
                                             4u,
                                             &text,
                                             &length))  &&
                           (text == source.text + 8)    &&
                           (length == 2u) );
    const bool none    = ( (!d_source_line_at(&source,
                                              0u,
                                              &text,
                                              &length))  &&
                           (!d_source_line_at(&source,
                                              5u,
                                              &text,
                                              &length))  &&
                           (!d_source_line_at(&empty,
                                              1u,
                                              &text,
                                              &length)) );
    const bool offsets = ( (d_source_line_of(&source,
                                             0u) == 1u)   &&
                           (d_source_line_of(&source,
                                             3u) == 1u)   &&
                           (d_source_line_of(&source,
                                             4u) == 2u)   &&
                           (d_source_line_of(&source,
                                             7u) == 3u)   &&
                           (d_source_line_of(&source,
                                             8u) == 4u)   &&
                           (d_source_line_of(&source,
                                             11u) == 5u)  &&
                           (d_source_line_of(&source,
                                             12u) == 0u)  &&
                           (d_source_line_of(NULL,
                                             0u) == 0u) );

    return ( (counted)  &&
             (first)    &&
             (third)    &&
             (none)     &&
             (offsets) );
}

/*
d_internal_c_source_reader
  Moving a reader, and a source's byte order mark.
  Tests the following:
  - a mark passed once, and nothing else taken for one
  - a seek works out the line and column again, and knows a line's first
    column; an offset past the end is held at the end
  - under UTF-8 a character's continuation bytes share its column; without
    it each byte has one
  - a match sees past a splice; a mismatch, or nothing to match, takes
    nothing
  - trigraphs translated only when asked
*/
static bool
d_internal_c_source_reader(void)
{
    struct dj_source source = { 0 };
    struct dj_reader reader = { 0 };

    d_source_init(&source,
                  "\xEF\xBB\xBF" "ab",
                  5u,
                  "t");

    const bool mark   = ( (d_source_skip_bom(&source))   &&
                          (source.length == 2u)          &&
                          (source.text[0] == 'a')        &&
                          (!d_source_skip_bom(&source))  &&
                          (!d_source_skip_bom(NULL)) );

    d_source_init(&source,
                  "ab\ncd",
                  5u,
                  "t");
    d_reader_init(&reader,
                  &source,
                  D_READER_OPT_NONE);
    d_reader_seek(&reader,
                  4u);

    const bool inside = ( (d_reader_line(&reader) == 2u)    &&
                          (d_reader_column(&reader) == 2u)  &&
                          (!d_reader_at_line_start(&reader)) );

    d_reader_seek(&reader,
                  3u);

    const bool start  = ( (d_reader_column(&reader) == 1u)  &&
                          (d_reader_at_line_start(&reader)) );

    d_reader_seek(&reader,
                  99u);

    const bool end    = ( (d_reader_offset(&reader) == 5u)  &&
                          (d_reader_line(&reader) == 2u)    &&
                          (d_reader_column(&reader) == 3u)  &&
                          (d_reader_next(&reader) == D_SOURCE_END) );

    d_source_init(&source,
                  "x\xC3\xA9y",
                  4u,
                  "t");
    d_reader_init(&reader,
                  &source,
                  D_READER_OPT_UTF8);
    d_reader_seek(&reader,
                  3u);

    const uint32_t utf8  = d_reader_column(&reader);

    d_reader_init(&reader,
                  &source,
                  D_READER_OPT_NONE);
    d_reader_seek(&reader,
                  3u);

    const bool     bytes = ( (utf8 == 3u)  &&
                             (d_reader_column(&reader) == 4u) );

    return ( (mark)    &&
             (inside)  &&
             (start)   &&
             (end)     &&
             (bytes) );
}

/*
d_internal_c_source_match
  Matching a run of logical characters, and trigraphs.
  Tests the following:
  - a match sees past a splice, and leaves the reader after the run
  - a mismatch takes nothing, and neither does an empty run
  - `??=` is `#` with trigraphs translated, and `?` without
*/
static bool
d_internal_c_source_match(void)
{
    struct dj_source source = { 0 };
    struct dj_reader reader = { 0 };

    d_source_init(&source,
                  "in\\\nt v",
                  7u,
                  "t");
    d_reader_init(&reader,
                  &source,
                  D_READER_OPT_NONE);

    const bool missed  = ( (!d_reader_match(&reader,
                                            "inx"))  &&
                           (!d_reader_match(&reader,
                                            ""))     &&
                           (d_reader_offset(&reader) == 0u) );
    const bool matched = ( (d_reader_match(&reader,
                                           "int"))     &&
                           (d_reader_peek(&reader,
                                          0u) == ' ')  &&
                           (d_reader_line(&reader) == 2u) );

    d_source_init(&source,
                  "?\?=",
                  3u,
                  "t");
    d_reader_init(&reader,
                  &source,
                  D_READER_OPT_TRIGRAPH);

    const int translated = d_reader_next(&reader);

    d_reader_init(&reader,
                  &source,
                  D_READER_OPT_NONE);

    const int kept       = d_reader_next(&reader);

    return ( (missed)             &&
             (matched)            &&
             (translated == '#')  &&
             (kept == '?') );
}

/*
d_internal_c_charset_sets
  A set filled, and a set narrowed to another.
  Tests the following:
  - filling puts all 256 byte values in
  - intersecting keeps only what both sets hold
*/
static bool
d_internal_c_charset_sets(void)
{
    struct dj_parse_charset all   = { { 0 } };
    struct dj_parse_charset some  = { { 0 } };
    struct dj_parse_charset other = { { 0 } };

    d_parse_charset_fill(&all);
    d_parse_charset_clear(&some);
    d_parse_charset_clear(&other);
    d_parse_charset_add(&some,
                        'a');
    d_parse_charset_add(&some,
                        'b');
    d_parse_charset_add(&some,
                        'c');
    d_parse_charset_add(&other,
                        'b');
    d_parse_charset_add(&other,
                        'c');
    d_parse_charset_add(&other,
                        'd');
    d_parse_charset_intersect(&some,
                              &other);

    return ( (d_parse_charset_count(&all) == 256u)  &&
             (d_parse_charset_test(&all,
                                   0u))             &&
             (d_parse_charset_test(&all,
                                   255u))           &&
             (d_parse_charset_count(&some) == 2u)   &&
             (!d_parse_charset_test(&some,
                                    'a'))           &&
             (d_parse_charset_test(&some,
                                   'b'))            &&
             (d_parse_charset_test(&some,
                                   'c'))            &&
             (!d_parse_charset_test(&some,
                                    'd')) );
}

// d_tests_parse_c
//   constant: the suite - every section this build has, the sink before the
// machine that reports into it, and the machine before the program it runs.
const struct dj_tests_section d_tests_parse_c[] =
{
    { "parse_c_diagnostics_tally",    d_internal_c_diagnostics_tally    },
    { "parse_c_diagnostics_identity", d_internal_c_diagnostics_identity },
    { "parse_c_diagnostics_render",   d_internal_c_diagnostics_render   },
#if ( (D_INTERNAL_PARSE_DIAG_FORMAT == 1)  &&  \
      (D_INTERNAL_PARSE_DIAG_TEXT == 1)    )
    { "parse_c_diagnostics_formatted",
      d_internal_c_diagnostics_formatted                                },
#endif  // D_INTERNAL_PARSE_DIAG_FORMAT && D_INTERNAL_PARSE_DIAG_TEXT
    { "parse_c_machine_dispatch",     d_internal_c_machine_dispatch     },
    { "parse_c_machine_faults",       d_internal_c_machine_faults       },
    { "parse_c_program_verify",       d_internal_c_program_verify       },
#if (D_INTERNAL_PARSE_PROGRAM_TRANSPORT == 1)
    { "parse_c_program_measure",      d_internal_c_program_measure      },
#endif  // D_INTERNAL_PARSE_PROGRAM_TRANSPORT
#if ( (D_INTERNAL_PARSE_PROGRAM_TRANSPORT == 1)  &&                            \
      (D_INTERNAL_PARSE_PROGRAM_HEAP == 1) )
    { "parse_c_program_untrusted",    d_internal_c_program_untrusted    },
#endif  // D_INTERNAL_PARSE_PROGRAM_TRANSPORT && D_INTERNAL_PARSE_PROGRAM_HEAP
    { "parse_c_program_identity",     d_internal_c_program_identity     },
    { "parse_c_program_reset",        d_internal_c_program_reset        },
    { "parse_c_source_lines",         d_internal_c_source_lines         },
    { "parse_c_source_reader",        d_internal_c_source_reader        },
    { "parse_c_source_match",         d_internal_c_source_match         },
    { "parse_c_charset_sets",         d_internal_c_charset_sets         }
};

// d_tests_parse_c_count
//   constant: how many sections the table above holds in this build.
const size_t d_tests_parse_c_count =
    D_ARRAY_COUNT(d_tests_parse_c);
