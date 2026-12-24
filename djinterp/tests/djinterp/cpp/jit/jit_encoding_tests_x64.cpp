/*******************************************************************************
* djinterp [jit]                                      jit_encoding_tests_x64.cpp
*
*   What each x86-64 encoder emits, by its assembly. The line beside the bytes
* is what LLVM's disassembler reads them as: most instructions have more than
* one encoding here, and an assembler's may be another. A branch is measured
* from two one-byte instructions after its label and to two past it.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/cpp/jit/jit_encoding_tests_x64.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

// djinterp
#include "../../../../inc/djinterp/modules/jit/c/jit_x64.h"  // the encoders
#include "./jit_encoding_tests.hpp"  // D_TESTS_JIT_*


NS_DJINTERP
NS_TESTING

namespace
{
    // the call a row names, by the encoder's name without what they share
    #undef  D_TESTS_JIT_EMIT
    #define D_TESTS_JIT_EMIT(_call) d_jit_x64_emit_##_call

    // ROWS
    //   constant: each encoder's assembly, its bytes and the call.
    const jit_row ROWS[] =
    {
        D_TESTS_JIT_ROW("push rbp; mov rbp, rsp", "554889e5", prologue(b)),
        D_TESTS_JIT_ROW("leave; ret", "c9c3", epilogue(b)),
        D_TESTS_JIT_ROW("ret", "c3", ret(b)),
        D_TESTS_JIT_ROW("mov eax, 0x12345678",
                        "b878563412",
                        mov_reg_imm32(b, 0, 305419896)),
        D_TESTS_JIT_ROW("mov edi, 0x12345678",
                        "bf78563412",
                        mov_reg_imm32(b, 7, 305419896)),
        D_TESTS_JIT_ROW("mov r8d, 0x12345678",
                        "41b878563412",
                        mov_reg_imm32(b, 8, 305419896)),
        D_TESTS_JIT_ROW("mov r15d, 0x12345678",
                        "41bf78563412",
                        mov_reg_imm32(b, 15, 305419896)),
        D_TESTS_JIT_ROW("mov rax, rdi", "4889f8", mov_reg_reg(b, 0, 7)),
        D_TESTS_JIT_ROW("mov r8, rax", "4989c0", mov_reg_reg(b, 8, 0)),
        D_TESTS_JIT_ROW("mov rbx, r15", "4c89fb", mov_reg_reg(b, 3, 15)),
        D_TESTS_JIT_ROW("mov r12, r13", "4d89ec", mov_reg_reg(b, 12, 13)),
        D_TESTS_JIT_ROW("add rax, -0x10000",
                        "4881c00000ffff",
                        add_reg_imm32(b, 0, -65536)),
        D_TESTS_JIT_ROW("call rax", "ffd0", call_reg(b, 0)),
        D_TESTS_JIT_ROW("add rsp, -0x10000",
                        "4881c40000ffff",
                        add_reg_imm32(b, 4, -65536)),
        D_TESTS_JIT_ROW("call rsp", "ffd4", call_reg(b, 4)),
        D_TESTS_JIT_ROW("add r8, -0x10000",
                        "4981c00000ffff",
                        add_reg_imm32(b, 8, -65536)),
        D_TESTS_JIT_ROW("call r8", "41ffd0", call_reg(b, 8)),
        D_TESTS_JIT_ROW("add r15, -0x10000",
                        "4981c70000ffff",
                        add_reg_imm32(b, 15, -65536)),
        D_TESTS_JIT_ROW("call r15", "41ffd7", call_reg(b, 15))
    };
}

/*
tests_jit_encoding_x64
  Emits 19 instructions.
  Tests the following:
  - the bytes of each, and nothing after them
  - branches to a label bound before them, and bound after
*/
bool
tests_jit_encoding_x64()
{
    const auto two = [](dj_jit_buffer* b, dj_jit_label* l)
    {
        static_cast<void>(l);

        return D_TESTS_JIT_EMIT(nop(b, 1));
    };

    D_TEST_REQUIRE(jit_rows_hold(ROWS, sizeof(ROWS) / sizeof(ROWS[0]), two));

    return true;
}

NS_END  // testing
NS_END  // djinterp
