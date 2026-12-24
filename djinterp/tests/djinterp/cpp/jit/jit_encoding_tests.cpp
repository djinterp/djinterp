/*******************************************************************************
* djinterp [jit]                                          jit_encoding_tests.cpp
*
*   The code buffer, its labels, and the program that runs the nine encoders'
* tables. Then, where the machine is one the module can write for, code is
* written, made executable and called.
*   In DTest's C face, built at C++11, C++17 and C++23.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/cpp/jit/jit_encoding_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.24
*******************************************************************************/

// std
#include <cstdio>   // std::printf
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../../../../inc/djinterp/modules/jit/c/jit_arm.h"
#include "../../../../inc/djinterp/modules/jit/c/jit_arm64.h"
#include "../../../../inc/djinterp/modules/jit/c/jit_mips.h"
#include "../../../../inc/djinterp/modules/jit/c/jit_ppc.h"
#include "../../../../inc/djinterp/modules/jit/c/jit_riscv.h"
#include "../../../../inc/djinterp/modules/jit/c/jit_s390x.h"
#include "../../../../inc/djinterp/modules/jit/c/jit_sparc.h"
#include "../../../../inc/djinterp/modules/jit/c/jit_x64.h"
#include "../../../../inc/djinterp/modules/jit/c/jit_x86.h"
#include "./jit_encoding_tests.hpp"  // jit_row, tests_jit_encoding_*
// re_std
#include "../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP
NS_TESTING

namespace
{
    // held
    //   function: what a buffer holds, in hexadecimal.
    std::string
    held(
        const dj_jit_buffer& _buffer
    )
    {
        static const char DIGITS[] = "0123456789abcdef";
        std::string       out;

        for (std::size_t i = 0; i < _buffer.size; ++i)
        {
            out += DIGITS[_buffer.code[i] >> 4];
            out += DIGITS[_buffer.code[i] & 15];
        }

        return out;
    }

    // digits
    //   function: a row's bytes without the spaces between its instructions.
    std::string
    digits(
        const char* _bytes
    )
    {
        std::string out;

        for (const char* at = _bytes; *at != '\0'; ++at)
        {
            if (*at != ' ')
            {
                out += *at;
            }
        }

        return out;
    }

    // fill
    //   function: puts so many zeros into a buffer.
    bool
    fill(
        dj_jit_buffer& _buffer,
        std::size_t    _count
    )
    {
        const std::vector<unsigned char> zeros(_count + 1u, 0u);

        return (d_jit_emit(&_buffer, zeros.data(), _count) == 0);
    }

    // reach
    //   struct: a branch, and how far from itself it can go.
    struct reach
    {
        const char* name;
        jit_emit_fn emit;
        std::size_t back;
        std::size_t forth;
        std::size_t step;
    };

    // reached
    //   function: what a branch over so many bytes gave: to a label bound
    // before it, or after it.
    int
    reached(
        const reach& _branch,
        std::size_t  _bytes,
        bool         _back
    )
    {
        dj_jit_buffer buffer;
        dj_jit_label  label;
        int           result = 1;

        d_jit_label_init(&label);

        if (d_jit_buffer_init(&buffer, _bytes + 64u) != 0)
        {
            return 1;
        }

        if (_back)
        {
            if ( (d_jit_label_bind(&buffer, &label) == 0) &&
                 (fill(buffer, _bytes)) )
            {
                result = _branch.emit(&buffer, &label);
            }
        }
        else if ( (_branch.emit(&buffer, &label) == 0) &&
                  (fill(buffer, _bytes - buffer.size)) )
        {
            result = d_jit_label_bind(&buffer, &label);
        }

        d_jit_buffer_release(&buffer);

        return result;
    }

    // doubled
    //   function: something for the code below to call.
    int
    doubled(
        int _number
    )
    {
        return (_number * 2);
    }
}

bool
jit_rows_hold(
    const jit_row* _rows,
    std::size_t    _count,
    jit_emit_fn    _nop
)
{
    bool ok = true;

    for (std::size_t i = 0; i < _count; ++i)
    {
        const jit_row& row    = _rows[i];
        dj_jit_buffer  buffer;
        dj_jit_label   label;
        int            result = 0;

        if (d_jit_buffer_init(&buffer, 64u) != 0)
        {
            return false;
        }

        d_jit_label_init(&label);

        if (row.label == jit_row::BEFORE)
        {
            result |= d_jit_label_bind(&buffer, &label);
            result |= _nop(&buffer, &label);
            result |= _nop(&buffer, &label);
        }

        result |= row.emit(&buffer, &label);

        if (row.label == jit_row::AFTER)
        {
            result |= _nop(&buffer, &label);
            result |= _nop(&buffer, &label);
            result |= d_jit_label_bind(&buffer, &label);
        }

        const std::string bytes = held(buffer);
        const bool        holds = (row.bytes)
            ? ( (result == 0) && (bytes == digits(row.bytes)) )
            : ( (result == -1) && (bytes.empty()) );

        if (!holds)
        {
            std::printf("  %s gave %d and %s, not %s\n",
                        row.text, result, bytes.c_str(),
                        (row.bytes) ? row.bytes : "a refusal");
            ok = false;
        }

        d_jit_buffer_release(&buffer);
    }

    return ok;
}

/*
tests_jit_encoding_buffer
  The buffer the encoders write into.
  Tests the following:
  - numbers of every width in it, least significant byte first
  - the bytes changed and read back, and nothing outside what was written
  - nothing more once it is full, executable or given back
*/
static
bool
tests_jit_encoding_buffer()
{
    dj_jit_buffer    buffer;
    re_std::uint32_t word = 0u;

    D_TEST_REQUIRE(d_jit_buffer_init(&buffer, 1u) == 0);
    D_TEST_REQUIRE(buffer.size == 0u);
    D_TEST_REQUIRE(buffer.capacity >= 1u);

    D_TEST_REQUIRE(d_jit_emit_u8(&buffer, 0x12u) == 0);
    D_TEST_REQUIRE(d_jit_emit_u16(&buffer, 0x3456u) == 0);
    D_TEST_REQUIRE(d_jit_emit_u32(&buffer, 0x789abcdeu) == 0);
    D_TEST_REQUIRE(d_jit_emit_u64(&buffer, 0x0123456789abcdefull) == 0);
    D_TEST_REQUIRE(held(buffer) == "125634debc9a78efcdab8967452301");

    D_TEST_REQUIRE(d_jit_buffer_read_u32(&buffer, 3u, &word) == 0);
    D_TEST_REQUIRE(word == 0x789abcdeu);
    D_TEST_REQUIRE(d_jit_buffer_read_u32(&buffer, 12u, &word) == -1);

    D_TEST_REQUIRE(d_jit_buffer_patch(&buffer, 0u, 0xffu, 1u) == 0);
    D_TEST_REQUIRE(d_jit_buffer_patch(&buffer, 1u, 0x1122u, 2u) == 0);
    D_TEST_REQUIRE(d_jit_buffer_patch(&buffer, 11u, 0x33445566u, 4u) == 0);
    D_TEST_REQUIRE(held(buffer) == "ff2211debc9a78efcdab8966554433");
    D_TEST_REQUIRE(d_jit_buffer_patch(&buffer, 0u, 0u, 3u) == -1);
    D_TEST_REQUIRE(d_jit_buffer_patch(&buffer, 12u, 0u, 4u) == -1);

    // to the last byte of it, and no further
    D_TEST_REQUIRE(fill(buffer, buffer.capacity - buffer.size));
    D_TEST_REQUIRE(d_jit_emit_u8(&buffer, 0u) == -1);
    D_TEST_REQUIRE(d_jit_emit(&buffer, "x", 1u) == -1);
    D_TEST_REQUIRE(buffer.size == buffer.capacity);

    if (d_jit_buffer_finalize(&buffer))
    {
        D_TEST_REQUIRE(d_jit_buffer_patch(&buffer, 0u, 0u, 1u) == -1);
    }

    d_jit_buffer_release(&buffer);
    D_TEST_REQUIRE(buffer.code == D_NULLPTR);
    D_TEST_REQUIRE(d_jit_emit_u8(&buffer, 0u) == -1);
    d_jit_buffer_release(&buffer);
    D_TEST_REQUIRE(d_jit_backend_name() != D_NULLPTR);

    return true;
}

/*
tests_jit_encoding_reach
  Branches as far as they can go, and one step further.
  Tests the following:
  - the furthest target each way
  - the next one refused, by the branch where its label is bound and by the
    binding where it wasn't
  - no more branches to a label that isn't bound than it has room for
*/
static
bool
tests_jit_encoding_reach()
{
    static const reach BRANCHES[] =
    {
        { "riscv beq",
          [](dj_jit_buffer* b, dj_jit_label* l)
          { return d_jit_riscv_emit_beq(b, 1, 2, l); },
          4096u, 4092u, 4u },
        { "riscv jal",
          [](dj_jit_buffer* b, dj_jit_label* l)
          { return d_jit_riscv_emit_jal(b, 1, l); },
          1048576u, 1048572u, 4u },
        // from the instruction after it
        { "mips beq",
          [](dj_jit_buffer* b, dj_jit_label* l)
          { return d_jit_mips_emit_beq(b, 1, 2, l); },
          131068u, 131072u, 4u },
        { "ppc beq",
          [](dj_jit_buffer* b, dj_jit_label* l)
          { return d_jit_ppc_emit_beq(b, 0, l); },
          32768u, 32764u, 4u },
        { "sparc bpcc",
          [](dj_jit_buffer* b, dj_jit_label* l)
          { return d_jit_sparc_emit_bpcc(b, 1u, 0, l); },
          1048576u, 1048572u, 4u },
        { "s390x brc",
          [](dj_jit_buffer* b, dj_jit_label* l)
          { return d_jit_s390x_emit_brc(b, 8u, l); },
          65536u, 65534u, 2u },
        { "arm64 b.eq",
          [](dj_jit_buffer* b, dj_jit_label* l)
          { return d_jit_arm64_emit_b_cond(b, 0, l); },
          1048576u, 1048572u, 4u },
        { "arm64 cbz",
          [](dj_jit_buffer* b, dj_jit_label* l)
          { return d_jit_arm64_emit_cbz(b, 0, l); },
          1048576u, 1048572u, 4u }
    };

    for (const reach& each : BRANCHES)
    {
        const bool holds =
            ( (reached(each, each.back, true) == 0)               &&
              (reached(each, each.back + each.step, true) == -1)  &&
              (reached(each, each.forth, false) == 0)             &&
              (reached(each, each.forth + each.step, false) == -1) );

        if (!holds)
        {
            std::printf("  %s\n", each.name);
        }

        D_TEST_REQUIRE(holds);
    }

    dj_jit_buffer buffer;
    dj_jit_label  label;

    D_TEST_REQUIRE(d_jit_buffer_init(&buffer, 1024u) == 0);
    d_jit_label_init(&label);

    for (int i = 0; i < D_JIT_LABEL_MAX_REFS; ++i)
    {
        D_TEST_REQUIRE(d_jit_riscv_emit_j(&buffer, &label) == 0);
    }

    D_TEST_REQUIRE(d_jit_riscv_emit_j(&buffer, &label) == -1);
    d_jit_buffer_release(&buffer);

    return true;
}

/*
emit_number
  A function for the machine this runs on, that returns a number.
*/
static
int
emit_number(
    dj_jit_buffer*  _buffer,
    re_std::int32_t _number
)
{
    const re_std::uint32_t bits   = static_cast<re_std::uint32_t>(_number);
    int                    result = 0;

#if D_ENV_JIT_TARGET_X64
    result |= d_jit_x64_emit_prologue(_buffer);
    result |= d_jit_x64_emit_mov_reg_imm32(_buffer, 0, bits - 5u);
    result |= d_jit_x64_emit_nop(_buffer, 23u);
    result |= d_jit_x64_emit_add_reg_imm32(_buffer, 0, 5);
    result |= d_jit_x64_emit_epilogue(_buffer);
#elif D_ENV_JIT_TARGET_X86
    result |= d_jit_x86_emit_prologue(_buffer);
    result |= d_jit_x86_emit_mov_reg_imm32(_buffer, 0, bits - 5u);
    result |= d_jit_x86_emit_nop(_buffer, 23u);
    result |= d_jit_x86_emit_add_reg_imm32(_buffer, 0, 5);
    result |= d_jit_x86_emit_epilogue(_buffer);
#elif D_ENV_JIT_TARGET_ARM64
    result |= d_jit_arm64_emit_mov_imm(_buffer, 0, bits);
    result |= d_jit_arm64_emit_ret(_buffer);
#elif D_ENV_JIT_TARGET_ARM
    result |= d_jit_arm_emit_mov_imm32(_buffer, 0, bits);
    result |= d_jit_arm_emit_bx(_buffer, 14);
#elif (D_ENV_JIT_TARGET_RISCV32 || D_ENV_JIT_TARGET_RISCV64)
    result |= d_jit_riscv_emit_li(_buffer, 10, _number);
    result |= d_jit_riscv_emit_ret(_buffer);
#elif ( (D_ENV_JIT_TARGET_MIPS32 || D_ENV_JIT_TARGET_MIPS64)  &&               \
        !D_ENV_ARCH_IS_BIG_ENDIAN )
    // its words are written little-endian; what follows a jump is run before it
    result |= d_jit_mips_emit_li(_buffer, 2, _number);
    result |= d_jit_mips_emit_jr(_buffer, 31);
    result |= d_jit_mips_emit_nop(_buffer);
#elif ( (D_ENV_JIT_TARGET_POWERPC32 || D_ENV_JIT_TARGET_POWERPC64)  &&         \
        !D_ENV_ARCH_IS_BIG_ENDIAN )
    // written little-endian too
    result |= d_jit_ppc_emit_li(_buffer, 3, _number);
    result |= d_jit_ppc_emit_blr(_buffer);
#elif D_ENV_JIT_TARGET_S390X
    result |= d_jit_s390x_emit_load_imm(_buffer, 2, _number);
    result |= d_jit_s390x_emit_br(_buffer, 14);
#elif (D_ENV_JIT_TARGET_SPARC32 || D_ENV_JIT_TARGET_SPARC64)
    // an int comes back with its sign above it: sra by nothing puts it there
    result |= d_jit_sparc_emit_set(_buffer, 8, _number);
    result |= d_jit_sparc_emit_retl(_buffer);
    result |= d_jit_sparc_emit_srai(_buffer, 8, 8, 0u);
#else
    (void)_buffer;
    (void)bits;
    result = -2;
#endif

    return result;
}

// D_TESTS_JIT_CALLS_CODE
//   macro: what marks a function that calls code the module wrote. Clang's
// check of function types, part of its sanitizer of undefined behaviour,
// reads the word before the callee, where a function Clang compiled keeps its
// type. Code the module wrote keeps none, and where it starts a page, nothing
// may be mapped before it.
#if defined(D_ENV_COMPILER_CLANG)
    #define D_TESTS_JIT_CALLS_CODE  __attribute__((no_sanitize("function")))
#else
    #define D_TESTS_JIT_CALLS_CODE
#endif

/*
tests_jit_encoding_run
  Code for the machine this runs on, where the module writes for it and the
system lets a program make code.
  Tests the following:
  - what it returns: a number loaded, the largest and the least among them
  - a function called from it
*/
D_TESTS_JIT_CALLS_CODE
static
bool
tests_jit_encoding_run()
{
    static const re_std::int32_t NUMBERS[] =
    {
        0,          1,          -1,         2047, 2048, -2049, 65536,
        0x7ffff7ff, 0x7ffff800, 0x7fffffff, -0x7fffffff - 1
    };

    for (const re_std::int32_t number : NUMBERS)
    {
        dj_jit_buffer buffer;

        if (d_jit_buffer_init(&buffer, 256u) != 0)
        {
            std::printf("  no memory for code here\n");

            return true;
        }

        const int result = emit_number(&buffer, number);

        if (result == -2)
        {
            d_jit_buffer_release(&buffer);
            std::printf("  no code is written for this machine\n");

            return true;
        }

        void* const code = d_jit_buffer_finalize(&buffer);

        D_TEST_REQUIRE(result == 0);
        D_TEST_REQUIRE(code != D_NULLPTR);
        D_TEST_REQUIRE(D_JIT_FUNC_PTR(re_std::int32_t (*)(), code)() == number);
#if (D_ENV_JIT_TARGET_RISCV64 || D_ENV_JIT_TARGET_S390X)
        // the whole register, which holds the number's sign above it
        D_TEST_REQUIRE(D_JIT_FUNC_PTR(re_std::int64_t (*)(), code)() ==
                       re_std::int64_t{ number });
#endif
        d_jit_buffer_release(&buffer);
    }

#if ( (D_ENV_JIT_TARGET_X64) &&                                                \
      !defined(_WIN32) )
    // the number it is given, doubled by a function whose address is in rax
    dj_jit_buffer          buffer;
    const re_std::uint64_t address = static_cast<re_std::uint64_t>(
        reinterpret_cast<re_std::uintptr_t>(&doubled));

    D_TEST_REQUIRE(d_jit_buffer_init(&buffer, 256u) == 0);
    D_TEST_REQUIRE(d_jit_x64_emit_prologue(&buffer) == 0);
    D_TEST_REQUIRE(d_jit_emit_u16(&buffer, 0xb848u) == 0);
    D_TEST_REQUIRE(d_jit_emit_u64(&buffer, address) == 0);
    D_TEST_REQUIRE(d_jit_x64_emit_call_reg(&buffer, 0) == 0);
    D_TEST_REQUIRE(d_jit_x64_emit_epilogue(&buffer) == 0);

    void* const code = d_jit_buffer_finalize(&buffer);

    D_TEST_REQUIRE(code != D_NULLPTR);
    D_TEST_REQUIRE(D_JIT_FUNC_PTR(int (*)(int), code)(21) == 42);
    d_jit_buffer_release(&buffer);
#else
    D_TEST_REQUIRE(doubled(21) == 42);
#endif

    return true;
}

NS_END  // testing
NS_END  // djinterp

int
main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec BUFFER[] =
    {
        D_TEST_CASE(tests_jit_encoding_buffer,
                    "the buffer code is written into"),
        D_TEST_CASE(tests_jit_encoding_reach,
                    "branches as far as they go"),
        D_TEST_CASE(tests_jit_encoding_run,
                    "code for this machine, called")
    };
    static const struct dj_test_case_spec ENCODERS[] =
    {
        D_TEST_CASE(tests_jit_encoding_x86, "x86"),
        D_TEST_CASE(tests_jit_encoding_x64, "x86-64"),
        D_TEST_CASE(tests_jit_encoding_arm, "32-bit Arm"),
        D_TEST_CASE(tests_jit_encoding_arm64, "64-bit Arm"),
        D_TEST_CASE(tests_jit_encoding_riscv, "RISC-V"),
        D_TEST_CASE(tests_jit_encoding_mips, "MIPS"),
        D_TEST_CASE(tests_jit_encoding_ppc, "PowerPC"),
        D_TEST_CASE(tests_jit_encoding_sparc, "SPARC"),
        D_TEST_CASE(tests_jit_encoding_s390x, "z/Architecture")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "buffer",
          "the code buffer and its labels",
          BUFFER,
          sizeof(BUFFER) / sizeof(BUFFER[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR },
        { "encoders",
          "each encoder's instructions and an assembler's",
          ENCODERS,
          sizeof(ENCODERS) / sizeof(ENCODERS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "jit",
        "the code the jit module writes",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "jit encoding",
                              modules,
                              1);
}
