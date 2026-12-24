/*******************************************************************************
* djinterp [jit]                                      jit_encoding_tests_arm.cpp
*
*   What each 32-bit Arm encoder emits, by its assembly. The bytes are LLVM's,
* whose assembler was given the line beside them, for Armv7 in its Arm state; a
* branch is measured from two instructions after its label and to two past it.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/cpp/jit/jit_encoding_tests_arm.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

// djinterp
#include "../../../../inc/djinterp/modules/jit/c/jit_arm.h"  // the encoders
#include "./jit_encoding_tests.hpp"  // D_TESTS_JIT_*


NS_DJINTERP
NS_TESTING

namespace
{
    // the call a row names, by the encoder's name without what they share
    #undef  D_TESTS_JIT_EMIT
    #define D_TESTS_JIT_EMIT(_call) d_jit_arm_emit_##_call

    // ROWS
    //   constant: each encoder's assembly, its bytes and the call.
    const jit_row ROWS[] =
    {
        D_TESTS_JIT_ROW("nop", "00f020e3", nop(b)),
        D_TESTS_JIT_ROW("mov r0, r1", "0100a0e1", mov_reg(b, 0, 1)),
        D_TESTS_JIT_ROW("mov r12, r11", "0bc0a0e1", mov_reg(b, 12, 11)),
        D_TESTS_JIT_ROW("mov r7, r14", "0e70a0e1", mov_reg(b, 7, 14)),
        D_TESTS_JIT_ROW("mov r0, #0", "0000a0e3", mov_imm(b, 0, 0)),
        D_TESTS_JIT_ROW("mov r12, #255", "ffc0a0e3", mov_imm(b, 12, 255)),
        D_TESTS_JIT_ROW("mov r3, #1020", "ff3fa0e3", mov_imm(b, 3, 1020)),
        D_TESTS_JIT_ROW("mov r4, #4278190080",
                        "ff44a0e3",
                        mov_imm(b, 4, 4278190080u)),
        D_TESTS_JIT_ROW("mov r5, #4026531855",
                        "ff52a0e3",
                        mov_imm(b, 5, 4026531855u)),
        D_TESTS_JIT_ROW("movw r1, #0x5678; movt r1, #0x1234",
                        "781605e3 341241e3",
                        mov_imm32(b, 1, 305419896)),
        D_TESTS_JIT_ROW("movw r0, #1", "010000e3", movw(b, 0, 1)),
        D_TESTS_JIT_ROW("movw r12, #65535", "ffcf0fe3", movw(b, 12, 65535)),
        D_TESTS_JIT_ROW("movw r3, #4660", "343201e3", movw(b, 3, 4660)),
        D_TESTS_JIT_ROW("movt r0, #1", "010040e3", movt(b, 0, 1)),
        D_TESTS_JIT_ROW("movt r12, #65535", "ffcf4fe3", movt(b, 12, 65535)),
        D_TESTS_JIT_ROW("movt r3, #4660", "343241e3", movt(b, 3, 4660)),
        D_TESTS_JIT_ROW("add r0, r1, r2", "020081e0", add_reg(b, 0, 1, 2)),
        D_TESTS_JIT_ROW("add r12, r11, r10",
                        "0ac08be0",
                        add_reg(b, 12, 11, 10)),
        D_TESTS_JIT_ROW("add r7, r14, r3", "03708ee0", add_reg(b, 7, 14, 3)),
        D_TESTS_JIT_ROW("sub r0, r1, r2", "020041e0", sub_reg(b, 0, 1, 2)),
        D_TESTS_JIT_ROW("sub r12, r11, r10",
                        "0ac04be0",
                        sub_reg(b, 12, 11, 10)),
        D_TESTS_JIT_ROW("sub r7, r14, r3", "03704ee0", sub_reg(b, 7, 14, 3)),
        D_TESTS_JIT_ROW("and r0, r1, r2", "020001e0", and_reg(b, 0, 1, 2)),
        D_TESTS_JIT_ROW("and r12, r11, r10",
                        "0ac00be0",
                        and_reg(b, 12, 11, 10)),
        D_TESTS_JIT_ROW("and r7, r14, r3", "03700ee0", and_reg(b, 7, 14, 3)),
        D_TESTS_JIT_ROW("orr r0, r1, r2", "020081e1", orr_reg(b, 0, 1, 2)),
        D_TESTS_JIT_ROW("orr r12, r11, r10",
                        "0ac08be1",
                        orr_reg(b, 12, 11, 10)),
        D_TESTS_JIT_ROW("orr r7, r14, r3", "03708ee1", orr_reg(b, 7, 14, 3)),
        D_TESTS_JIT_ROW("eor r0, r1, r2", "020021e0", eor_reg(b, 0, 1, 2)),
        D_TESTS_JIT_ROW("eor r12, r11, r10",
                        "0ac02be0",
                        eor_reg(b, 12, 11, 10)),
        D_TESTS_JIT_ROW("eor r7, r14, r3", "03702ee0", eor_reg(b, 7, 14, 3)),
        D_TESTS_JIT_ROW("mul r0, r1, r2", "910200e0", mul(b, 0, 1, 2)),
        D_TESTS_JIT_ROW("mul r12, r11, r10", "9b0a0ce0", mul(b, 12, 11, 10)),
        D_TESTS_JIT_ROW("mul r7, r14, r3", "9e0307e0", mul(b, 7, 14, 3)),
        D_TESTS_JIT_ROW("cmp r0, r1", "010050e1", cmp_reg(b, 0, 1)),
        D_TESTS_JIT_ROW("cmp r12, r11", "0b005ce1", cmp_reg(b, 12, 11)),
        D_TESTS_JIT_ROW("cmp r7, r14", "0e0057e1", cmp_reg(b, 7, 14)),
        D_TESTS_JIT_ROW("add r0, r1, #1", "010081e2", add_imm(b, 0, 1, 1)),
        D_TESTS_JIT_ROW("add r12, r11, #255",
                        "ffc08be2",
                        add_imm(b, 12, 11, 255)),
        D_TESTS_JIT_ROW("add r7, r14, #65280",
                        "ff7c8ee2",
                        add_imm(b, 7, 14, 65280)),
        D_TESTS_JIT_ROW("sub r0, r1, #1", "010041e2", sub_imm(b, 0, 1, 1)),
        D_TESTS_JIT_ROW("sub r12, r11, #255",
                        "ffc04be2",
                        sub_imm(b, 12, 11, 255)),
        D_TESTS_JIT_ROW("sub r7, r14, #65280",
                        "ff7c4ee2",
                        sub_imm(b, 7, 14, 65280)),
        D_TESTS_JIT_ROW("cmp r0, #0", "000050e3", cmp_imm(b, 0, 0)),
        D_TESTS_JIT_ROW("cmp r12, #4080", "ff0e5ce3", cmp_imm(b, 12, 4080)),
        D_TESTS_JIT_ROW("ldr r0, [r1, #4]", "040091e5", ldr(b, 0, 1, 4)),
        D_TESTS_JIT_ROW("ldr r12, [r11, #4095]",
                        "ffcf9be5",
                        ldr(b, 12, 11, 4095)),
        D_TESTS_JIT_ROW("ldr r7, [r14, #0]", "00709ee5", ldr(b, 7, 14, 0)),
        D_TESTS_JIT_ROW("str r0, [r1, #4]", "040081e5", str(b, 0, 1, 4)),
        D_TESTS_JIT_ROW("str r12, [r11, #4095]",
                        "ffcf8be5",
                        str(b, 12, 11, 4095)),
        D_TESTS_JIT_ROW("str r7, [r14, #0]", "00708ee5", str(b, 7, 14, 0)),
        D_TESTS_JIT_ROW("stmdb sp!, {r4-r7, lr}", "f0402de9", push(b, 16624)),
        D_TESTS_JIT_ROW("ldmia sp!, {r4-r7, pc}", "f080bde8", pop(b, 33008)),
        D_TESTS_JIT_BACK("b .-8", "00f020e3 00f020e3 fcffffea", b(b, l)),
        D_TESTS_JIT_FORTH("b .+12", "010000ea 00f020e3 00f020e3", b(b, l)),
        D_TESTS_JIT_BACK("bl .-8", "00f020e3 00f020e3 fcffffeb", bl(b, l)),
        D_TESTS_JIT_FORTH("bl .+12", "010000eb 00f020e3 00f020e3", bl(b, l)),
        D_TESTS_JIT_BACK("beq .-8",
                         "00f020e3 00f020e3 fcffff0a",
                         b_cond(b, 0, l)),
        D_TESTS_JIT_FORTH("beq .+12",
                          "0100000a 00f020e3 00f020e3",
                          b_cond(b, 0, l)),
        D_TESTS_JIT_BACK("bne .-8",
                         "00f020e3 00f020e3 fcffff1a",
                         b_cond(b, 1, l)),
        D_TESTS_JIT_FORTH("bne .+12",
                          "0100001a 00f020e3 00f020e3",
                          b_cond(b, 1, l)),
        D_TESTS_JIT_BACK("blt .-8",
                         "00f020e3 00f020e3 fcffffba",
                         b_cond(b, 11, l)),
        D_TESTS_JIT_FORTH("blt .+12",
                          "010000ba 00f020e3 00f020e3",
                          b_cond(b, 11, l)),
        D_TESTS_JIT_BACK("ble .-8",
                         "00f020e3 00f020e3 fcffffda",
                         b_cond(b, 13, l)),
        D_TESTS_JIT_FORTH("ble .+12",
                          "010000da 00f020e3 00f020e3",
                          b_cond(b, 13, l)),
        D_TESTS_JIT_ROW("bx r0", "10ff2fe1", bx(b, 0)),
        D_TESTS_JIT_ROW("bx r14", "1eff2fe1", bx(b, 14))
    };

    // REFUSED
    //   constant: calls whose last operand its field can't hold.
    const jit_row REFUSED[] =
    {
        D_TESTS_JIT_REFUSED(mov_imm(b, 1, 257)),
        D_TESTS_JIT_REFUSED(add_imm(b, 1, 2, 257)),
        D_TESTS_JIT_REFUSED(sub_imm(b, 1, 2, 257)),
        D_TESTS_JIT_REFUSED(cmp_imm(b, 1, 257)),
        D_TESTS_JIT_REFUSED(ldr(b, 1, 2, 4096)),
        D_TESTS_JIT_REFUSED(str(b, 1, 2, 4096))
    };
}

/*
tests_jit_encoding_arm
  Emits 67 instructions and tries 6 that can't be.
  Tests the following:
  - the bytes of each, and nothing after them
  - branches to a label bound before them, and bound after
  - -1, and nothing emitted, for an operand its field can't hold
*/
bool
tests_jit_encoding_arm()
{
    const auto two = [](dj_jit_buffer* b, dj_jit_label* l)
    {
        static_cast<void>(l);

        return D_TESTS_JIT_EMIT(nop(b));
    };

    D_TEST_REQUIRE(jit_rows_hold(ROWS, sizeof(ROWS) / sizeof(ROWS[0]), two));
    D_TEST_REQUIRE(jit_rows_hold(REFUSED,
                                 sizeof(REFUSED) / sizeof(REFUSED[0]),
                                 two));

    return true;
}

NS_END  // testing
NS_END  // djinterp
