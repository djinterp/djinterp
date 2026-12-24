/*******************************************************************************
* djinterp [jit]                                    jit_encoding_tests_arm64.cpp
*
*   What each 64-bit Arm encoder emits, by its assembly. The bytes are LLVM's,
* whose assembler was given the line beside them, for AArch64; a branch is
* measured from two instructions after its label and to two past it.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/cpp/jit/jit_encoding_tests_arm64.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

// djinterp
#include "../../../../inc/djinterp/modules/jit/c/jit_arm64.h"  // the encoders
#include "./jit_encoding_tests.hpp"  // D_TESTS_JIT_*


NS_DJINTERP
NS_TESTING

namespace
{
    // the call a row names, by the encoder's name without what they share
    #undef  D_TESTS_JIT_EMIT
    #define D_TESTS_JIT_EMIT(_call) d_jit_arm64_emit_##_call

    // ROWS
    //   constant: each encoder's assembly, its bytes and the call.
    const jit_row ROWS[] =
    {
        D_TESTS_JIT_ROW("nop", "1f2003d5", nop(b)),
        D_TESTS_JIT_ROW("mov x0, x1", "e00301aa", mov_reg(b, 0, 1)),
        D_TESTS_JIT_ROW("mov x30, x29", "fe031daa", mov_reg(b, 30, 29)),
        D_TESTS_JIT_ROW("mov x9, x15", "e9030faa", mov_reg(b, 9, 15)),
        D_TESTS_JIT_ROW("movz x0, #1, lsl #0", "200080d2", movz(b, 0, 1, 0)),
        D_TESTS_JIT_ROW("movz x30, #65535, lsl #48",
                        "feffffd2",
                        movz(b, 30, 65535, 48)),
        D_TESTS_JIT_ROW("movz x9, #4660, lsl #16",
                        "8946a2d2",
                        movz(b, 9, 4660, 16)),
        D_TESTS_JIT_ROW("movk x0, #1, lsl #0", "200080f2", movk(b, 0, 1, 0)),
        D_TESTS_JIT_ROW("movk x30, #65535, lsl #48",
                        "fefffff2",
                        movk(b, 30, 65535, 48)),
        D_TESTS_JIT_ROW("movk x9, #4660, lsl #16",
                        "8946a2f2",
                        movk(b, 9, 4660, 16)),
        D_TESTS_JIT_ROW("movn x0, #1, lsl #0", "20008092", movn(b, 0, 1, 0)),
        D_TESTS_JIT_ROW("movn x30, #65535, lsl #48",
                        "feffff92",
                        movn(b, 30, 65535, 48)),
        D_TESTS_JIT_ROW("movn x9, #4660, lsl #16",
                        "8946a292",
                        movn(b, 9, 4660, 16)),
        D_TESTS_JIT_ROW("movz x5, #0", "050080d2", mov_imm(b, 5, 0)),
        D_TESTS_JIT_ROW("movz x5, #0xffff", "e5ff9fd2", mov_imm(b, 5, 65535)),
        D_TESTS_JIT_ROW("movz x5, #0; movk x5, #1, lsl #16",
                        "050080d2 2500a0f2",
                        mov_imm(b, 5, 65536)),
        D_TESTS_JIT_ROW("movz x7, #0xdef0; movk x7, #0x9abc, lsl #16; movk x7, "
                        "#0x5678, lsl #32; movk x7, #0x1234, lsl #48",
                        "07de9bd2 8757b3f2 07cfcaf2 8746e2f2",
                        mov_imm(b, 7, 1311768467463790320ll)),
        D_TESTS_JIT_ROW("movz x7, #1; movk x7, #0x8000, lsl #48",
                        "270080d2 0700f0f2",
                        mov_imm(b, 7, 0x8000000000000001ull)),
        D_TESTS_JIT_ROW("add x0, x1, x2", "2000028b", add_reg(b, 0, 1, 2)),
        D_TESTS_JIT_ROW("add x30, x29, x28",
                        "be031c8b",
                        add_reg(b, 30, 29, 28)),
        D_TESTS_JIT_ROW("add x9, x15, x17", "e901118b", add_reg(b, 9, 15, 17)),
        D_TESTS_JIT_ROW("sub x0, x1, x2", "200002cb", sub_reg(b, 0, 1, 2)),
        D_TESTS_JIT_ROW("sub x30, x29, x28",
                        "be031ccb",
                        sub_reg(b, 30, 29, 28)),
        D_TESTS_JIT_ROW("sub x9, x15, x17", "e90111cb", sub_reg(b, 9, 15, 17)),
        D_TESTS_JIT_ROW("and x0, x1, x2", "2000028a", and_reg(b, 0, 1, 2)),
        D_TESTS_JIT_ROW("and x30, x29, x28",
                        "be031c8a",
                        and_reg(b, 30, 29, 28)),
        D_TESTS_JIT_ROW("and x9, x15, x17", "e901118a", and_reg(b, 9, 15, 17)),
        D_TESTS_JIT_ROW("orr x0, x1, x2", "200002aa", orr_reg(b, 0, 1, 2)),
        D_TESTS_JIT_ROW("orr x30, x29, x28",
                        "be031caa",
                        orr_reg(b, 30, 29, 28)),
        D_TESTS_JIT_ROW("orr x9, x15, x17", "e90111aa", orr_reg(b, 9, 15, 17)),
        D_TESTS_JIT_ROW("eor x0, x1, x2", "200002ca", eor_reg(b, 0, 1, 2)),
        D_TESTS_JIT_ROW("eor x30, x29, x28",
                        "be031cca",
                        eor_reg(b, 30, 29, 28)),
        D_TESTS_JIT_ROW("eor x9, x15, x17", "e90111ca", eor_reg(b, 9, 15, 17)),
        D_TESTS_JIT_ROW("mul x0, x1, x2", "207c029b", mul(b, 0, 1, 2)),
        D_TESTS_JIT_ROW("mul x30, x29, x28", "be7f1c9b", mul(b, 30, 29, 28)),
        D_TESTS_JIT_ROW("mul x9, x15, x17", "e97d119b", mul(b, 9, 15, 17)),
        D_TESTS_JIT_ROW("cmp x0, x1", "1f0001eb", cmp_reg(b, 0, 1)),
        D_TESTS_JIT_ROW("cmp x30, x29", "df031deb", cmp_reg(b, 30, 29)),
        D_TESTS_JIT_ROW("cmp x9, x15", "3f010feb", cmp_reg(b, 9, 15)),
        D_TESTS_JIT_ROW("add x0, x1, #1", "20040091", add_imm(b, 0, 1, 1, 0)),
        D_TESTS_JIT_ROW("add x30, x29, #4095, lsl #12",
                        "beff7f91",
                        add_imm(b, 30, 29, 4095, 1)),
        D_TESTS_JIT_ROW("add x9, x15, #16",
                        "e9410091",
                        add_imm(b, 9, 15, 16, 0)),
        D_TESTS_JIT_ROW("sub x0, x1, #1", "200400d1", sub_imm(b, 0, 1, 1, 0)),
        D_TESTS_JIT_ROW("sub x30, x29, #4095, lsl #12",
                        "beff7fd1",
                        sub_imm(b, 30, 29, 4095, 1)),
        D_TESTS_JIT_ROW("sub x9, x15, #16",
                        "e94100d1",
                        sub_imm(b, 9, 15, 16, 0)),
        D_TESTS_JIT_ROW("cmp x0, #1", "1f0400f1", cmp_imm(b, 0, 1, 0)),
        D_TESTS_JIT_ROW("cmp x30, #4095, lsl #12",
                        "dfff7ff1",
                        cmp_imm(b, 30, 4095, 1)),
        D_TESTS_JIT_ROW("ldr x0, [x1, #8]", "200440f9", ldr(b, 0, 1, 8)),
        D_TESTS_JIT_ROW("ldr x30, [x29, #32760]",
                        "beff7ff9",
                        ldr(b, 30, 29, 32760)),
        D_TESTS_JIT_ROW("ldr x9, [x15, #0]", "e90140f9", ldr(b, 9, 15, 0)),
        D_TESTS_JIT_ROW("str x0, [x1, #8]", "200400f9", str(b, 0, 1, 8)),
        D_TESTS_JIT_ROW("str x30, [x29, #32760]",
                        "beff3ff9",
                        str(b, 30, 29, 32760)),
        D_TESTS_JIT_ROW("str x9, [x15, #0]", "e90100f9", str(b, 9, 15, 0)),
        D_TESTS_JIT_BACK("b .-8", "1f2003d5 1f2003d5 feffff17", b(b, l)),
        D_TESTS_JIT_FORTH("b .+12", "03000014 1f2003d5 1f2003d5", b(b, l)),
        D_TESTS_JIT_BACK("bl .-8", "1f2003d5 1f2003d5 feffff97", bl(b, l)),
        D_TESTS_JIT_FORTH("bl .+12", "03000094 1f2003d5 1f2003d5", bl(b, l)),
        D_TESTS_JIT_BACK("b.eq .-8",
                         "1f2003d5 1f2003d5 c0ffff54",
                         b_cond(b, 0, l)),
        D_TESTS_JIT_FORTH("b.eq .+12",
                          "60000054 1f2003d5 1f2003d5",
                          b_cond(b, 0, l)),
        D_TESTS_JIT_BACK("b.ne .-8",
                         "1f2003d5 1f2003d5 c1ffff54",
                         b_cond(b, 1, l)),
        D_TESTS_JIT_FORTH("b.ne .+12",
                          "61000054 1f2003d5 1f2003d5",
                          b_cond(b, 1, l)),
        D_TESTS_JIT_BACK("b.lt .-8",
                         "1f2003d5 1f2003d5 cbffff54",
                         b_cond(b, 11, l)),
        D_TESTS_JIT_FORTH("b.lt .+12",
                          "6b000054 1f2003d5 1f2003d5",
                          b_cond(b, 11, l)),
        D_TESTS_JIT_BACK("b.le .-8",
                         "1f2003d5 1f2003d5 cdffff54",
                         b_cond(b, 13, l)),
        D_TESTS_JIT_FORTH("b.le .+12",
                          "6d000054 1f2003d5 1f2003d5",
                          b_cond(b, 13, l)),
        D_TESTS_JIT_BACK("cbz x0, .-8",
                         "1f2003d5 1f2003d5 c0ffffb4",
                         cbz(b, 0, l)),
        D_TESTS_JIT_FORTH("cbz x0, .+12",
                          "600000b4 1f2003d5 1f2003d5",
                          cbz(b, 0, l)),
        D_TESTS_JIT_BACK("cbz x30, .-8",
                         "1f2003d5 1f2003d5 deffffb4",
                         cbz(b, 30, l)),
        D_TESTS_JIT_FORTH("cbz x30, .+12",
                          "7e0000b4 1f2003d5 1f2003d5",
                          cbz(b, 30, l)),
        D_TESTS_JIT_BACK("cbnz x0, .-8",
                         "1f2003d5 1f2003d5 c0ffffb5",
                         cbnz(b, 0, l)),
        D_TESTS_JIT_FORTH("cbnz x0, .+12",
                          "600000b5 1f2003d5 1f2003d5",
                          cbnz(b, 0, l)),
        D_TESTS_JIT_BACK("cbnz x30, .-8",
                         "1f2003d5 1f2003d5 deffffb5",
                         cbnz(b, 30, l)),
        D_TESTS_JIT_FORTH("cbnz x30, .+12",
                          "7e0000b5 1f2003d5 1f2003d5",
                          cbnz(b, 30, l)),
        D_TESTS_JIT_ROW("ret", "c0035fd6", ret(b)),
        D_TESTS_JIT_ROW("ret x0", "00005fd6", ret_reg(b, 0)),
        D_TESTS_JIT_ROW("ret x17", "20025fd6", ret_reg(b, 17)),
        D_TESTS_JIT_ROW("br x0", "00001fd6", br(b, 0)),
        D_TESTS_JIT_ROW("br x17", "20021fd6", br(b, 17)),
        D_TESTS_JIT_ROW("blr x0", "00003fd6", blr(b, 0)),
        D_TESTS_JIT_ROW("blr x17", "20023fd6", blr(b, 17))
    };

    // REFUSED
    //   constant: calls whose last operand its field can't hold.
    const jit_row REFUSED[] =
    {
        D_TESTS_JIT_REFUSED(movz(b, 1, 2, 8)),
        D_TESTS_JIT_REFUSED(movz(b, 1, 2, 64)),
        D_TESTS_JIT_REFUSED(movk(b, 1, 2, 8)),
        D_TESTS_JIT_REFUSED(movk(b, 1, 2, 64)),
        D_TESTS_JIT_REFUSED(movn(b, 1, 2, 8)),
        D_TESTS_JIT_REFUSED(movn(b, 1, 2, 64)),
        D_TESTS_JIT_REFUSED(add_imm(b, 1, 2, 4096, 0)),
        D_TESTS_JIT_REFUSED(sub_imm(b, 1, 2, 4096, 0)),
        D_TESTS_JIT_REFUSED(cmp_imm(b, 1, 4096, 0)),
        D_TESTS_JIT_REFUSED(ldr(b, 1, 2, 4)),
        D_TESTS_JIT_REFUSED(ldr(b, 1, 2, 32768)),
        D_TESTS_JIT_REFUSED(str(b, 1, 2, 4)),
        D_TESTS_JIT_REFUSED(str(b, 1, 2, 32768))
    };
}

/*
tests_jit_encoding_arm64
  Emits 80 instructions and tries 13 that can't be.
  Tests the following:
  - the bytes of each, and nothing after them
  - branches to a label bound before them, and bound after
  - -1, and nothing emitted, for an operand its field can't hold
*/
bool
tests_jit_encoding_arm64()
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
