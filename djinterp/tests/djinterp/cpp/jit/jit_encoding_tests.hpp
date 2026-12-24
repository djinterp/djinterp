/*******************************************************************************
* djinterp [jit]                                          jit_encoding_tests.hpp
*
*   What the encoding suites share: a row, which is an instruction's assembly,
* its bytes and the call that emits it, and the function that holds a table of
* them. Each architecture's table is in a file of its own.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/cpp/jit/jit_encoding_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef DJINTERP_TESTS_JIT_ENCODING_HPP
#define DJINTERP_TESTS_JIT_ENCODING_HPP 1

// std
#include <cstddef>  // std::size_t
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/jit/c/jit.h"  // dj_jit_buffer
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


// D_TESTS_JIT_ROW
//   macro: an instruction's assembly, its bytes in hexadecimal, in the order
// they are in memory, and the call that emits it into b.
#define D_TESTS_JIT_ROW(_text, _bytes, _call)                                  \
    { _text, _bytes, D_TESTS_JIT_CALL(_call), jit_row::NO_LABEL }

// D_TESTS_JIT_BACK
//   macro: a branch to l, which is bound two instructions before it.
#define D_TESTS_JIT_BACK(_text, _bytes, _call)                                 \
    { _text, _bytes, D_TESTS_JIT_CALL(_call), jit_row::BEFORE }

// D_TESTS_JIT_FORTH
//   macro: a branch to l, which is bound two instructions after it.
#define D_TESTS_JIT_FORTH(_text, _bytes, _call)                                \
    { _text, _bytes, D_TESTS_JIT_CALL(_call), jit_row::AFTER }

// D_TESTS_JIT_REFUSED
//   macro: a call that can't be encoded.
#define D_TESTS_JIT_REFUSED(_call)                                             \
    { #_call, D_NULLPTR, D_TESTS_JIT_CALL(_call), jit_row::NO_LABEL }

// D_TESTS_JIT_CALL
//   macro: a call, as a function of the buffer b and the label l.
#define D_TESTS_JIT_CALL(_call)                                                \
    [](dj_jit_buffer* b, dj_jit_label* l)                                      \
    {                                                                          \
        static_cast<void>(l);                                                  \
                                                                               \
        return D_TESTS_JIT_EMIT(_call);                                        \
    }

NS_DJINTERP
NS_TESTING

// jit_emit_fn
//   type: something that emits into a buffer, and may branch to a label.
using jit_emit_fn = int (*)(dj_jit_buffer*, dj_jit_label*);

// jit_row
//   struct: one row of a table.
struct jit_row
{
    // DLabel
    //   enum: where the label a row branches to is bound.
    enum DLabel
    {
        NO_LABEL,
        BEFORE,
        AFTER
    };

    const char* text;
    const char* bytes;  // or null, where it is to be refused
    jit_emit_fn emit;
    DLabel      label;
};

// jit_rows_hold
//   function: whether every row of a table emits its bytes and nothing else, or
// is refused and emits nothing. _nop emits an instruction to put between a
// branch and its label. The rows that don't hold are printed.
bool
jit_rows_hold(
    const jit_row* _rows,
    std::size_t    _count,
    jit_emit_fn    _nop
);

bool tests_jit_encoding_arm();
bool tests_jit_encoding_arm64();
bool tests_jit_encoding_mips();
bool tests_jit_encoding_ppc();
bool tests_jit_encoding_riscv();
bool tests_jit_encoding_s390x();
bool tests_jit_encoding_sparc();
bool tests_jit_encoding_x64();
bool tests_jit_encoding_x86();

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TESTS_JIT_ENCODING_HPP
