/*******************************************************************************
* djinterp [jit]                                                     jit_riscv.c
*
* djinterp RISC-V (RV32I / RV64I) JIT encoder - implementation (jit_riscv.h).
*   Emitters assemble each instruction from its opcode and funct fields via the
* six format encoders, then emit one 32-bit little-endian word. Branch and jump
* displacements are patched by the two relocations at the top (the RISC-V B-
* and J-type immediate bit-scrambles), invoked by the label facility in jit.h.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/jit/c/jit_riscv.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.16
*                                                            revised: 2026.12.23
*******************************************************************************/

#include "../../../../../inc/djinterp/modules/jit/c/jit_riscv.h"  // corresponding header


//==============================================================================
// 1.  RELOCATIONS + FORMAT ENCODERS
//==============================================================================

/**
 * @brief Patches a branch's B-type immediate so it reaches the target.
 *
 * @param[in,out] _buf     the buffer that holds the branch.
 * @param[in]     _at      the branch's offset in the buffer.
 * @param[in]     _target  the target's offset in the buffer.
 * @return 0 on success, or -1 when the displacement is misaligned or out of
 *         range, or the branch is not in the buffer.
 *
 * Measured from the branch itself; the offset is even.
 */
static
int
d_jit_riscv_reloc_branch(
    dj_jit_buffer* _buf,
    size_t         _at,
    size_t         _target
)
{
    long long off = (long long)_target - (long long)_at;
    uint32_t  uoff = 0;
    uint32_t  imm = 0;
    uint32_t  w = 0;
    if (off & 1)
    {
        return -1;
    }

    if ( (off < -4096) ||
         (off > 4094) )
    {
        return -1;
    }

    uoff = (uint32_t)(long)off;
    imm = (((uoff >> 12) & 1u) << 31)
        | (((uoff >>  5) & 0x3Fu) << 25)
        | (((uoff >>  1) & 0x0Fu) << 8)
        | (((uoff >> 11) & 1u) << 7);
    if (d_jit_buffer_read_u32(_buf,
                              _at,
                              &w) != 0)
    {
        return -1;
    }

    w = (w & ~0xFE000F80u) | imm;

    return d_jit_buffer_patch(_buf,
                              _at,
                              w,
                              4);
}

/**
 * @brief Patches a jal's J-type immediate so it reaches the target.
 *
 * @param[in,out] _buf     the buffer that holds the branch.
 * @param[in]     _at      the branch's offset in the buffer.
 * @param[in]     _target  the target's offset in the buffer.
 * @return 0 on success, or -1 when the displacement is misaligned or out of
 *         range, or the branch is not in the buffer.
 *
 * Measured from the jal itself; the offset is even.
 */
static
int
d_jit_riscv_reloc_jal(
    dj_jit_buffer* _buf,
    size_t         _at,
    size_t         _target
)
{
    long long off = (long long)_target - (long long)_at;
    uint32_t  uoff = 0;
    uint32_t  imm = 0;
    uint32_t  w = 0;
    if (off & 1)
    {
        return -1;
    }

    if ( (off < -1048576) ||
         (off > 1048574) )
    {
        return -1;
    }

    uoff = (uint32_t)(long)off;
    imm = (((uoff >> 20) & 1u) << 31)
        | (((uoff >>  1) & 0x3FFu) << 21)
        | (((uoff >> 11) & 1u) << 20)
        | (((uoff >> 12) & 0xFFu) << 12);
    if (d_jit_buffer_read_u32(_buf,
                              _at,
                              &w) != 0)
    {
        return -1;
    }

    w = (w & ~0xFFFFF000u) | imm;

    return d_jit_buffer_patch(_buf,
                              _at,
                              w,
                              4);
}

/**
 * @brief Says whether a value fits 12 signed bits.
 *
 * @param[in] _v  the value.
 * @return 1 when it fits, 0 when it does not.
 */
static
int
d_jit_riscv_fits_imm12(
    int32_t _v
)
{
    return ( (_v >= -2048) &&
             (_v <= 2047) );
}

/**
 * @brief Assembles an R-type word.
 *
 * @param[in] _op   the opcode.
 * @param[in] _f3   funct3.
 * @param[in] _f7   funct7.
 * @param[in] _rd   the rd register.
 * @param[in] _rs1  the rs1 register.
 * @param[in] _rs2  the rs2 register.
 * @return the word.
 */
static
uint32_t
d_jit_riscv_r(
    uint32_t _op,
    uint32_t _f3,
    uint32_t _f7,
    int      _rd,
    int      _rs1,
    int      _rs2
)
{
    return _op
         | (((uint32_t)_rd  & 0x1F) << 7)
         | ((_f3 & 7u) << 12)
         | (((uint32_t)_rs1 & 0x1F) << 15)
         | (((uint32_t)_rs2 & 0x1F) << 20)
         | ((_f7 & 0x7Fu) << 25);
}

/**
 * @brief Assembles an I-type word.
 *
 * @param[in] _op   the opcode.
 * @param[in] _f3   funct3.
 * @param[in] _rd   the rd register.
 * @param[in] _rs1  the rs1 register.
 * @param[in] _imm  the immediate; its low 12 bits are used.
 * @return the word.
 */
static
uint32_t
d_jit_riscv_i(
    uint32_t _op,
    uint32_t _f3,
    int      _rd,
    int      _rs1,
    int32_t  _imm
)
{
    return _op
         | (((uint32_t)_rd  & 0x1F) << 7)
         | ((_f3 & 7u) << 12)
         | (((uint32_t)_rs1 & 0x1F) << 15)
         | (((uint32_t)_imm & 0xFFFu) << 20);
}

/**
 * @brief Assembles an S-type word.
 *
 * @param[in] _op   the opcode.
 * @param[in] _f3   funct3.
 * @param[in] _rs1  the rs1 register.
 * @param[in] _rs2  the rs2 register.
 * @param[in] _imm  the immediate; its low 12 bits are used, split across the
 *                  two fields.
 * @return the word.
 */
static
uint32_t
d_jit_riscv_s(
    uint32_t _op,
    uint32_t _f3,
    int      _rs1,
    int      _rs2,
    int32_t  _imm
)
{
    uint32_t u = (uint32_t)_imm;

    return _op
         | ((u & 0x1Fu) << 7)
         | ((_f3 & 7u) << 12)
         | (((uint32_t)_rs1 & 0x1F) << 15)
         | (((uint32_t)_rs2 & 0x1F) << 20)
         | (((u >> 5) & 0x7Fu) << 25);
}

/**
 * @brief Assembles a U-type word.
 *
 * @param[in] _op     the opcode.
 * @param[in] _rd     the rd register.
 * @param[in] _imm20  the immediate; its low 20 bits are used.
 * @return the word.
 */
static
uint32_t
d_jit_riscv_u(
    uint32_t _op,
    int      _rd,
    uint32_t _imm20
)
{
    return _op
         | (((uint32_t)_rd & 0x1F) << 7)
         | ((_imm20 & 0xFFFFFu) << 12);
}

/**
 * @brief Assembles a shift-immediate word.
 *
 * @param[in] _op     the opcode.
 * @param[in] _f3     funct3.
 * @param[in] _top6   the six bits above the shift amount (31-26).
 * @param[in] _rd     the rd register.
 * @param[in] _rs1    the rs1 register.
 * @param[in] _shamt  the shift amount, 6 bits.
 * @return the word.
 */
static
uint32_t
d_jit_riscv_shift(
    uint32_t _op,
    uint32_t _f3,
    uint32_t _top6,
    int      _rd,
    int      _rs1,
    unsigned _shamt
)
{
    return _op
         | (((uint32_t)_rd  & 0x1F) << 7)
         | ((_f3 & 7u) << 12)
         | (((uint32_t)_rs1 & 0x1F) << 15)
         | (((uint32_t)_shamt & 0x3Fu) << 20)
         | ((_top6 & 0x3Fu) << 26);
}

/**
 * @brief Assembles a B-type word with a zero offset.
 *
 * @param[in] _f3   funct3, the comparison.
 * @param[in] _rs1  the rs1 register.
 * @param[in] _rs2  the rs2 register.
 * @return the word.
 */
static
uint32_t
d_jit_riscv_bbase(
    uint32_t _f3,
    int      _rs1,
    int      _rs2
)
{
    return D_JIT_RISCV_OP_BRANCH
         | ((_f3 & 7u) << 12)
         | (((uint32_t)_rs1 & 0x1F) << 15)
         | (((uint32_t)_rs2 & 0x1F) << 20);
}

/**
 * @brief Emits a branch word, then records the label's reference to it.
 *
 * @param[in,out] _buf     the buffer.
 * @param[in]     _word    the branch word, its offset zero.
 * @param[in,out] _target  the label.
 * @return 0 on success, or -1 when the word cannot be appended or linked to its
 *         label.
 */
static
int
d_jit_riscv_emit_branch(
    dj_jit_buffer* _buf,
    uint32_t       _word,
    dj_jit_label*  _target
)
{
    size_t at = _buf->size;
    if (d_jit_emit_u32(_buf,
                       _word) != 0)
    {
        return -1;
    }

    return d_jit_label_reference(_buf,
                                 _target,
                                 at,
                                 d_jit_riscv_reloc_branch);
}

/**
 * @brief Emits a jal, then records the label's reference to it.
 *
 * @param[in,out] _buf     the buffer.
 * @param[in]     _rd      the rd register.
 * @param[in,out] _target  the label.
 * @return 0 on success, or -1 when the word cannot be appended or linked to its
 *         label.
 */
static
int
d_jit_riscv_emit_jump(
    dj_jit_buffer* _buf,
    int            _rd,
    dj_jit_label*  _target
)
{
    uint32_t w = D_JIT_RISCV_OP_JAL | (((uint32_t)_rd & 0x1F) << 7);
    size_t   at = _buf->size;
    if (d_jit_emit_u32(_buf,
                       w) != 0)
    {
        return -1;
    }

    return d_jit_label_reference(_buf,
                                 _target,
                                 at,
                                 d_jit_riscv_reloc_jal);
}


//==============================================================================
// 2.  REGISTER-REGISTER ALU (R-TYPE)
//==============================================================================

/*
d_jit_riscv_emit_add
  An R-type word: opcode D_JIT_RISCV_OP_OP, funct3 0x0, funct7 0x00.
*/
int
d_jit_riscv_emit_add(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_riscv_r(D_JIT_RISCV_OP_OP,
                                        0x0,
                                        0x00,
                                        _rd,
                                        _rs1,
                                        _rs2));
}

/*
d_jit_riscv_emit_sub
  An R-type word: opcode D_JIT_RISCV_OP_OP, funct3 0x0, funct7 0x20.
*/
int
d_jit_riscv_emit_sub(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_riscv_r(D_JIT_RISCV_OP_OP,
                                        0x0,
                                        0x20,
                                        _rd,
                                        _rs1,
                                        _rs2));
}

/*
d_jit_riscv_emit_sll
  An R-type word: opcode D_JIT_RISCV_OP_OP, funct3 0x1, funct7 0x00.
*/
int
d_jit_riscv_emit_sll(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_riscv_r(D_JIT_RISCV_OP_OP,
                                        0x1,
                                        0x00,
                                        _rd,
                                        _rs1,
                                        _rs2));
}

/*
d_jit_riscv_emit_slt
  An R-type word: opcode D_JIT_RISCV_OP_OP, funct3 0x2, funct7 0x00.
*/
int
d_jit_riscv_emit_slt(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_riscv_r(D_JIT_RISCV_OP_OP,
                                        0x2,
                                        0x00,
                                        _rd,
                                        _rs1,
                                        _rs2));
}

/*
d_jit_riscv_emit_sltu
  An R-type word: opcode D_JIT_RISCV_OP_OP, funct3 0x3, funct7 0x00.
*/
int
d_jit_riscv_emit_sltu(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_riscv_r(D_JIT_RISCV_OP_OP,
                                        0x3,
                                        0x00,
                                        _rd,
                                        _rs1,
                                        _rs2));
}

/*
d_jit_riscv_emit_xor
  An R-type word: opcode D_JIT_RISCV_OP_OP, funct3 0x4, funct7 0x00.
*/
int
d_jit_riscv_emit_xor(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_riscv_r(D_JIT_RISCV_OP_OP,
                                        0x4,
                                        0x00,
                                        _rd,
                                        _rs1,
                                        _rs2));
}

/*
d_jit_riscv_emit_srl
  An R-type word: opcode D_JIT_RISCV_OP_OP, funct3 0x5, funct7 0x00.
*/
int
d_jit_riscv_emit_srl(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_riscv_r(D_JIT_RISCV_OP_OP,
                                        0x5,
                                        0x00,
                                        _rd,
                                        _rs1,
                                        _rs2));
}

/*
d_jit_riscv_emit_sra
  An R-type word: opcode D_JIT_RISCV_OP_OP, funct3 0x5, funct7 0x20.
*/
int
d_jit_riscv_emit_sra(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_riscv_r(D_JIT_RISCV_OP_OP,
                                        0x5,
                                        0x20,
                                        _rd,
                                        _rs1,
                                        _rs2));
}

/*
d_jit_riscv_emit_or
  An R-type word: opcode D_JIT_RISCV_OP_OP, funct3 0x6, funct7 0x00.
*/
int
d_jit_riscv_emit_or(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_riscv_r(D_JIT_RISCV_OP_OP,
                                        0x6,
                                        0x00,
                                        _rd,
                                        _rs1,
                                        _rs2));
}

/*
d_jit_riscv_emit_and
  An R-type word: opcode D_JIT_RISCV_OP_OP, funct3 0x7, funct7 0x00.
*/
int
d_jit_riscv_emit_and(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_riscv_r(D_JIT_RISCV_OP_OP,
                                        0x7,
                                        0x00,
                                        _rd,
                                        _rs1,
                                        _rs2));
}

/*
d_jit_riscv_emit_mul
  An R-type word: opcode D_JIT_RISCV_OP_OP, funct3 0x0, funct7 0x01.
*/
int
d_jit_riscv_emit_mul(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_riscv_r(D_JIT_RISCV_OP_OP,
                                        0x0,
                                        0x01,
                                        _rd,
                                        _rs1,
                                        _rs2));
}


//==============================================================================
// 3.  REGISTER-IMMEDIATE ALU (I-TYPE)
//==============================================================================

/*
d_jit_riscv_emit_addi
  An I-type word: opcode D_JIT_RISCV_OP_OP_IMM, funct3 0x0. -1 when _imm does
not fit 12 signed bits.
*/
int
d_jit_riscv_emit_addi(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_riscv_fits_imm12(_imm))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_i(D_JIT_RISCV_OP_OP_IMM,
                                        0x0,
                                        _rd,
                                        _rs1,
                                        _imm));
}

/*
d_jit_riscv_emit_slti
  An I-type word: opcode D_JIT_RISCV_OP_OP_IMM, funct3 0x2. -1 when _imm does
not fit 12 signed bits.
*/
int
d_jit_riscv_emit_slti(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_riscv_fits_imm12(_imm))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_i(D_JIT_RISCV_OP_OP_IMM,
                                        0x2,
                                        _rd,
                                        _rs1,
                                        _imm));
}

/*
d_jit_riscv_emit_sltiu
  An I-type word: opcode D_JIT_RISCV_OP_OP_IMM, funct3 0x3. -1 when _imm does
not fit 12 signed bits.
*/
int
d_jit_riscv_emit_sltiu(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_riscv_fits_imm12(_imm))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_i(D_JIT_RISCV_OP_OP_IMM,
                                        0x3,
                                        _rd,
                                        _rs1,
                                        _imm));
}

/*
d_jit_riscv_emit_xori
  An I-type word: opcode D_JIT_RISCV_OP_OP_IMM, funct3 0x4. -1 when _imm does
not fit 12 signed bits.
*/
int
d_jit_riscv_emit_xori(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_riscv_fits_imm12(_imm))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_i(D_JIT_RISCV_OP_OP_IMM,
                                        0x4,
                                        _rd,
                                        _rs1,
                                        _imm));
}

/*
d_jit_riscv_emit_ori
  An I-type word: opcode D_JIT_RISCV_OP_OP_IMM, funct3 0x6. -1 when _imm does
not fit 12 signed bits.
*/
int
d_jit_riscv_emit_ori(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_riscv_fits_imm12(_imm))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_i(D_JIT_RISCV_OP_OP_IMM,
                                        0x6,
                                        _rd,
                                        _rs1,
                                        _imm));
}

/*
d_jit_riscv_emit_andi
  An I-type word: opcode D_JIT_RISCV_OP_OP_IMM, funct3 0x7. -1 when _imm does
not fit 12 signed bits.
*/
int
d_jit_riscv_emit_andi(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_riscv_fits_imm12(_imm))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_i(D_JIT_RISCV_OP_OP_IMM,
                                        0x7,
                                        _rd,
                                        _rs1,
                                        _imm));
}


//==============================================================================
// 4.  SHIFT-IMMEDIATE
//==============================================================================

/*
d_jit_riscv_emit_slli
  A shift-immediate word: opcode D_JIT_RISCV_OP_OP_IMM, funct3 0x1, top bits
0x00. -1 when _shamt exceeds 63.
*/
int
d_jit_riscv_emit_slli(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    unsigned       _shamt
)
{
    if (_shamt > 63)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_shift(D_JIT_RISCV_OP_OP_IMM,
                                            0x1,
                                            0x00,
                                            _rd,
                                            _rs1,
                                            _shamt));
}

/*
d_jit_riscv_emit_srli
  A shift-immediate word: opcode D_JIT_RISCV_OP_OP_IMM, funct3 0x5, top bits
0x00. -1 when _shamt exceeds 63.
*/
int
d_jit_riscv_emit_srli(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    unsigned       _shamt
)
{
    if (_shamt > 63)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_shift(D_JIT_RISCV_OP_OP_IMM,
                                            0x5,
                                            0x00,
                                            _rd,
                                            _rs1,
                                            _shamt));
}

/*
d_jit_riscv_emit_srai
  A shift-immediate word: opcode D_JIT_RISCV_OP_OP_IMM, funct3 0x5, top bits
0x10. -1 when _shamt exceeds 63.
*/
int
d_jit_riscv_emit_srai(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    unsigned       _shamt
)
{
    if (_shamt > 63)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_shift(D_JIT_RISCV_OP_OP_IMM,
                                            0x5,
                                            0x10,
                                            _rd,
                                            _rs1,
                                            _shamt));
}


//==============================================================================
// 5.  LOADS
//==============================================================================

/*
d_jit_riscv_emit_lb
  An I-type word: opcode D_JIT_RISCV_OP_LOAD, funct3 0x0. -1 when _off does not
fit 12 signed bits.
*/
int
d_jit_riscv_emit_lb(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _base,
    int32_t        _off
)
{
    if (!d_jit_riscv_fits_imm12(_off))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_i(D_JIT_RISCV_OP_LOAD,
                                        0x0,
                                        _rd,
                                        _base,
                                        _off));
}

/*
d_jit_riscv_emit_lh
  An I-type word: opcode D_JIT_RISCV_OP_LOAD, funct3 0x1. -1 when _off does not
fit 12 signed bits.
*/
int
d_jit_riscv_emit_lh(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _base,
    int32_t        _off
)
{
    if (!d_jit_riscv_fits_imm12(_off))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_i(D_JIT_RISCV_OP_LOAD,
                                        0x1,
                                        _rd,
                                        _base,
                                        _off));
}

/*
d_jit_riscv_emit_lw
  An I-type word: opcode D_JIT_RISCV_OP_LOAD, funct3 0x2. -1 when _off does not
fit 12 signed bits.
*/
int
d_jit_riscv_emit_lw(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _base,
    int32_t        _off
)
{
    if (!d_jit_riscv_fits_imm12(_off))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_i(D_JIT_RISCV_OP_LOAD,
                                        0x2,
                                        _rd,
                                        _base,
                                        _off));
}

/*
d_jit_riscv_emit_lbu
  An I-type word: opcode D_JIT_RISCV_OP_LOAD, funct3 0x4. -1 when _off does not
fit 12 signed bits.
*/
int
d_jit_riscv_emit_lbu(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _base,
    int32_t        _off
)
{
    if (!d_jit_riscv_fits_imm12(_off))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_i(D_JIT_RISCV_OP_LOAD,
                                        0x4,
                                        _rd,
                                        _base,
                                        _off));
}

/*
d_jit_riscv_emit_lhu
  An I-type word: opcode D_JIT_RISCV_OP_LOAD, funct3 0x5. -1 when _off does not
fit 12 signed bits.
*/
int
d_jit_riscv_emit_lhu(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _base,
    int32_t        _off
)
{
    if (!d_jit_riscv_fits_imm12(_off))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_i(D_JIT_RISCV_OP_LOAD,
                                        0x5,
                                        _rd,
                                        _base,
                                        _off));
}


//==============================================================================
// 6.  STORES
//==============================================================================

/*
d_jit_riscv_emit_sb
  An S-type word: opcode D_JIT_RISCV_OP_STORE, funct3 0x0. -1 when _off does not
fit 12 signed bits.
*/
int
d_jit_riscv_emit_sb(
    dj_jit_buffer* _buf,
    int            _src,
    int            _base,
    int32_t        _off
)
{
    if (!d_jit_riscv_fits_imm12(_off))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_s(D_JIT_RISCV_OP_STORE,
                                        0x0,
                                        _base,
                                        _src,
                                        _off));
}

/*
d_jit_riscv_emit_sh
  An S-type word: opcode D_JIT_RISCV_OP_STORE, funct3 0x1. -1 when _off does not
fit 12 signed bits.
*/
int
d_jit_riscv_emit_sh(
    dj_jit_buffer* _buf,
    int            _src,
    int            _base,
    int32_t        _off
)
{
    if (!d_jit_riscv_fits_imm12(_off))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_s(D_JIT_RISCV_OP_STORE,
                                        0x1,
                                        _base,
                                        _src,
                                        _off));
}

/*
d_jit_riscv_emit_sw
  An S-type word: opcode D_JIT_RISCV_OP_STORE, funct3 0x2. -1 when _off does not
fit 12 signed bits.
*/
int
d_jit_riscv_emit_sw(
    dj_jit_buffer* _buf,
    int            _src,
    int            _base,
    int32_t        _off
)
{
    if (!d_jit_riscv_fits_imm12(_off))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_s(D_JIT_RISCV_OP_STORE,
                                        0x2,
                                        _base,
                                        _src,
                                        _off));
}


//==============================================================================
// 7.  UPPER IMMEDIATES (U-TYPE)
//==============================================================================

/*
d_jit_riscv_emit_lui
  A U-type word: opcode D_JIT_RISCV_OP_LUI.
*/
int
d_jit_riscv_emit_lui(
    dj_jit_buffer* _buf,
    int            _rd,
    uint32_t       _imm20
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_riscv_u(D_JIT_RISCV_OP_LUI,
                                        _rd,
                                        _imm20));
}

/*
d_jit_riscv_emit_auipc
  A U-type word: opcode D_JIT_RISCV_OP_AUIPC.
*/
int
d_jit_riscv_emit_auipc(
    dj_jit_buffer* _buf,
    int            _rd,
    uint32_t       _imm20
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_riscv_u(D_JIT_RISCV_OP_AUIPC,
                                        _rd,
                                        _imm20));
}


//==============================================================================
// 8.  BRANCHES
//==============================================================================

/*
d_jit_riscv_emit_beq
  A B-type branch, funct3 0x0, linked to the label.
*/
int
d_jit_riscv_emit_beq(
    dj_jit_buffer* _buf,
    int            _rs1,
    int            _rs2,
    dj_jit_label*  _target
)
{
    return d_jit_riscv_emit_branch(_buf,
                                   d_jit_riscv_bbase(0x0,
                                                     _rs1,
                                                     _rs2),
                                   _target);
}

/*
d_jit_riscv_emit_bne
  A B-type branch, funct3 0x1, linked to the label.
*/
int
d_jit_riscv_emit_bne(
    dj_jit_buffer* _buf,
    int            _rs1,
    int            _rs2,
    dj_jit_label*  _target
)
{
    return d_jit_riscv_emit_branch(_buf,
                                   d_jit_riscv_bbase(0x1,
                                                     _rs1,
                                                     _rs2),
                                   _target);
}

/*
d_jit_riscv_emit_blt
  A B-type branch, funct3 0x4, linked to the label.
*/
int
d_jit_riscv_emit_blt(
    dj_jit_buffer* _buf,
    int            _rs1,
    int            _rs2,
    dj_jit_label*  _target
)
{
    return d_jit_riscv_emit_branch(_buf,
                                   d_jit_riscv_bbase(0x4,
                                                     _rs1,
                                                     _rs2),
                                   _target);
}

/*
d_jit_riscv_emit_bge
  A B-type branch, funct3 0x5, linked to the label.
*/
int
d_jit_riscv_emit_bge(
    dj_jit_buffer* _buf,
    int            _rs1,
    int            _rs2,
    dj_jit_label*  _target
)
{
    return d_jit_riscv_emit_branch(_buf,
                                   d_jit_riscv_bbase(0x5,
                                                     _rs1,
                                                     _rs2),
                                   _target);
}

/*
d_jit_riscv_emit_bltu
  A B-type branch, funct3 0x6, linked to the label.
*/
int
d_jit_riscv_emit_bltu(
    dj_jit_buffer* _buf,
    int            _rs1,
    int            _rs2,
    dj_jit_label*  _target
)
{
    return d_jit_riscv_emit_branch(_buf,
                                   d_jit_riscv_bbase(0x6,
                                                     _rs1,
                                                     _rs2),
                                   _target);
}

/*
d_jit_riscv_emit_bgeu
  A B-type branch, funct3 0x7, linked to the label.
*/
int
d_jit_riscv_emit_bgeu(
    dj_jit_buffer* _buf,
    int            _rs1,
    int            _rs2,
    dj_jit_label*  _target
)
{
    return d_jit_riscv_emit_branch(_buf,
                                   d_jit_riscv_bbase(0x7,
                                                     _rs1,
                                                     _rs2),
                                   _target);
}


//==============================================================================
// 9.  JUMPS
//==============================================================================

/*
d_jit_riscv_emit_jal
  A jal, linked to the label.
*/
int
d_jit_riscv_emit_jal(
    dj_jit_buffer* _buf,
    int            _rd,
    dj_jit_label*  _target
)
{
    return d_jit_riscv_emit_jump(_buf,
                                 _rd,
                                 _target);
}

/*
d_jit_riscv_emit_jalr
  An I-type word: opcode D_JIT_RISCV_OP_JALR, funct3 0x0. -1 when _off does not
fit 12 signed bits.
*/
int
d_jit_riscv_emit_jalr(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _off
)
{
    if (!d_jit_riscv_fits_imm12(_off))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_i(D_JIT_RISCV_OP_JALR,
                                        0x0,
                                        _rd,
                                        _rs1,
                                        _off));
}

/*
d_jit_riscv_emit_j
  A jal, linked to the label.
*/
int
d_jit_riscv_emit_j(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_riscv_emit_jump(_buf,
                                 D_JIT_RISCV_REG_ZERO,
                                 _target);
}

/*
d_jit_riscv_emit_call
  A jal, linked to the label.
*/
int
d_jit_riscv_emit_call(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_riscv_emit_jump(_buf,
                                 D_JIT_RISCV_REG_RA,
                                 _target);
}

/*
d_jit_riscv_emit_ret
  An I-type word: opcode D_JIT_RISCV_OP_JALR, funct3 0x0.
*/
int
d_jit_riscv_emit_ret(
    dj_jit_buffer* _buf
)
{
    // jalr zero, 0(ra)

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_i(D_JIT_RISCV_OP_JALR,
                                        0x0,
                                        D_JIT_RISCV_REG_ZERO,
                                        D_JIT_RISCV_REG_RA,
                                        0));
}

/*
d_jit_riscv_emit_jr
  An I-type word: opcode D_JIT_RISCV_OP_JALR, funct3 0x0.
*/
int
d_jit_riscv_emit_jr(
    dj_jit_buffer* _buf,
    int            _rs1
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_riscv_i(D_JIT_RISCV_OP_JALR,
                                        0x0,
                                        D_JIT_RISCV_REG_ZERO,
                                        _rs1,
                                        0));
}

/*
d_jit_riscv_emit_beqz
  A B-type branch, funct3 0x0, linked to the label.
*/
int
d_jit_riscv_emit_beqz(
    dj_jit_buffer* _buf,
    int            _rs1,
    dj_jit_label*  _target
)
{
    return d_jit_riscv_emit_branch(_buf,
                                   d_jit_riscv_bbase(0x0,
                                                     _rs1,
                                                     D_JIT_RISCV_REG_ZERO),
                                   _target);
}

/*
d_jit_riscv_emit_bnez
  A B-type branch, funct3 0x1, linked to the label.
*/
int
d_jit_riscv_emit_bnez(
    dj_jit_buffer* _buf,
    int            _rs1,
    dj_jit_label*  _target
)
{
    return d_jit_riscv_emit_branch(_buf,
                                   d_jit_riscv_bbase(0x1,
                                                     _rs1,
                                                     D_JIT_RISCV_REG_ZERO),
                                   _target);
}


//==============================================================================
// 10. PSEUDO-INSTRUCTIONS
//==============================================================================

/*
d_jit_riscv_emit_nop
  An I-type word: opcode D_JIT_RISCV_OP_OP_IMM, funct3 0x0.
*/
int
d_jit_riscv_emit_nop(
    dj_jit_buffer* _buf
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_riscv_i(D_JIT_RISCV_OP_OP_IMM,
                                        0x0,
                                        D_JIT_RISCV_REG_ZERO,
                                        D_JIT_RISCV_REG_ZERO,
                                        0));
}

/*
d_jit_riscv_emit_mv
  An I-type word: opcode D_JIT_RISCV_OP_OP_IMM, funct3 0x0.
*/
int
d_jit_riscv_emit_mv(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_riscv_i(D_JIT_RISCV_OP_OP_IMM,
                                        0x0,
                                        _rd,
                                        _rs,
                                        0));
}

/*
d_jit_riscv_emit_li
  addi from zero when the value fits 12 signed bits; otherwise lui with the high
20 bits, rounded up when the low 12 are negative, then addi with the low 12,
which addi sign-extends.
*/
int
d_jit_riscv_emit_li(
    dj_jit_buffer* _buf,
    int            _rd,
    int32_t        _imm
)
{
    long long hi = 0;
    int32_t   lo = 0;
    if (d_jit_riscv_fits_imm12(_imm))
    {
        return d_jit_emit_u32(_buf,
                              d_jit_riscv_i(D_JIT_RISCV_OP_OP_IMM,
                                            0x0,
                                            _rd,
                                            D_JIT_RISCV_REG_ZERO,
                                            _imm));
    }

    // lui high 20 bits (with carry from the signed low 12), then addi
    hi = ((long long)_imm + 0x800) >> 12;
    lo = (int32_t)((long long)_imm - (hi * 4096));
    if (d_jit_emit_u32(_buf,
                       d_jit_riscv_u(D_JIT_RISCV_OP_LUI,
                                     _rd,
                                     (uint32_t)hi)) != 0)
    {
        return -1;
    }

    // from 0x7FFFF800 up the carry makes a lui of 0x80000, which RV64 reads as
    // negative: an addi would leave the upper half set, and an xori of the
    // same negative immediate clears it, and is the addi's equal on RV32
    const int funct3 = ( (_imm > 0) &&
                         (hi == 0x80000) )
                       ? 0x4
                       : 0x0;

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_i(D_JIT_RISCV_OP_OP_IMM,
                                        funct3,
                                        _rd,
                                        _rd,
                                        lo));
}


//==============================================================================
// 11. RV64I-ONLY (INVALID ON RV32)
//==============================================================================

/*
d_jit_riscv_emit_lwu
  An I-type word: opcode D_JIT_RISCV_OP_LOAD, funct3 0x6. -1 when _off does not
fit 12 signed bits.
*/
int
d_jit_riscv_emit_lwu(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _base,
    int32_t        _off
)
{
    if (!d_jit_riscv_fits_imm12(_off))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_i(D_JIT_RISCV_OP_LOAD,
                                        0x6,
                                        _rd,
                                        _base,
                                        _off));
}

/*
d_jit_riscv_emit_ld
  An I-type word: opcode D_JIT_RISCV_OP_LOAD, funct3 0x3. -1 when _off does not
fit 12 signed bits.
*/
int
d_jit_riscv_emit_ld(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _base,
    int32_t        _off
)
{
    if (!d_jit_riscv_fits_imm12(_off))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_i(D_JIT_RISCV_OP_LOAD,
                                        0x3,
                                        _rd,
                                        _base,
                                        _off));
}

/*
d_jit_riscv_emit_sd
  An S-type word: opcode D_JIT_RISCV_OP_STORE, funct3 0x3. -1 when _off does not
fit 12 signed bits.
*/
int
d_jit_riscv_emit_sd(
    dj_jit_buffer* _buf,
    int            _src,
    int            _base,
    int32_t        _off
)
{
    if (!d_jit_riscv_fits_imm12(_off))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_s(D_JIT_RISCV_OP_STORE,
                                        0x3,
                                        _base,
                                        _src,
                                        _off));
}

/*
d_jit_riscv_emit_addiw
  An I-type word: opcode D_JIT_RISCV_OP_OP_IMM_32, funct3 0x0. -1 when _imm does
not fit 12 signed bits.
*/
int
d_jit_riscv_emit_addiw(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_riscv_fits_imm12(_imm))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_i(D_JIT_RISCV_OP_OP_IMM_32,
                                        0x0,
                                        _rd,
                                        _rs1,
                                        _imm));
}

/*
d_jit_riscv_emit_slliw
  An R-type word: opcode D_JIT_RISCV_OP_OP_IMM_32, funct3 0x1, funct7 0x00. -1
when _shamt exceeds 31.
*/
int
d_jit_riscv_emit_slliw(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    unsigned       _shamt
)
{
    if (_shamt > 31)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_r(D_JIT_RISCV_OP_OP_IMM_32,
                                        0x1,
                                        0x00,
                                        _rd,
                                        _rs1,
                                        (int)_shamt));
}

/*
d_jit_riscv_emit_srliw
  An R-type word: opcode D_JIT_RISCV_OP_OP_IMM_32, funct3 0x5, funct7 0x00. -1
when _shamt exceeds 31.
*/
int
d_jit_riscv_emit_srliw(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    unsigned       _shamt
)
{
    if (_shamt > 31)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_r(D_JIT_RISCV_OP_OP_IMM_32,
                                        0x5,
                                        0x00,
                                        _rd,
                                        _rs1,
                                        (int)_shamt));
}

/*
d_jit_riscv_emit_sraiw
  An R-type word: opcode D_JIT_RISCV_OP_OP_IMM_32, funct3 0x5, funct7 0x20. -1
when _shamt exceeds 31.
*/
int
d_jit_riscv_emit_sraiw(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    unsigned       _shamt
)
{
    if (_shamt > 31)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_riscv_r(D_JIT_RISCV_OP_OP_IMM_32,
                                        0x5,
                                        0x20,
                                        _rd,
                                        _rs1,
                                        (int)_shamt));
}

/*
d_jit_riscv_emit_addw
  An R-type word: opcode D_JIT_RISCV_OP_OP_32, funct3 0x0, funct7 0x00.
*/
int
d_jit_riscv_emit_addw(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_riscv_r(D_JIT_RISCV_OP_OP_32,
                                        0x0,
                                        0x00,
                                        _rd,
                                        _rs1,
                                        _rs2));
}

/*
d_jit_riscv_emit_subw
  An R-type word: opcode D_JIT_RISCV_OP_OP_32, funct3 0x0, funct7 0x20.
*/
int
d_jit_riscv_emit_subw(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_riscv_r(D_JIT_RISCV_OP_OP_32,
                                        0x0,
                                        0x20,
                                        _rd,
                                        _rs1,
                                        _rs2));
}

/*
d_jit_riscv_emit_sllw
  An R-type word: opcode D_JIT_RISCV_OP_OP_32, funct3 0x1, funct7 0x00.
*/
int
d_jit_riscv_emit_sllw(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_riscv_r(D_JIT_RISCV_OP_OP_32,
                                        0x1,
                                        0x00,
                                        _rd,
                                        _rs1,
                                        _rs2));
}

/*
d_jit_riscv_emit_srlw
  An R-type word: opcode D_JIT_RISCV_OP_OP_32, funct3 0x5, funct7 0x00.
*/
int
d_jit_riscv_emit_srlw(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_riscv_r(D_JIT_RISCV_OP_OP_32,
                                        0x5,
                                        0x00,
                                        _rd,
                                        _rs1,
                                        _rs2));
}

/*
d_jit_riscv_emit_sraw
  An R-type word: opcode D_JIT_RISCV_OP_OP_32, funct3 0x5, funct7 0x20.
*/
int
d_jit_riscv_emit_sraw(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_riscv_r(D_JIT_RISCV_OP_OP_32,
                                        0x5,
                                        0x20,
                                        _rd,
                                        _rs1,
                                        _rs2));
}


//==============================================================================
// 12. DIAGNOSTICS
//==============================================================================

/*
d_jit_riscv_reg_name
  The name from a table of the ABI names of the 32 registers, indexed by the
number; "?" outside it.
*/
const char*
d_jit_riscv_reg_name(
    int _reg
)
{
    static const char* const names[32] = {
        "zero", "ra", "sp",  "gp",  "tp", "t0", "t1", "t2",
        "s0",   "s1", "a0",  "a1",  "a2", "a3", "a4", "a5",
        "a6",   "a7", "s2",  "s3",  "s4", "s5", "s6", "s7",
        "s8",   "s9", "s10", "s11", "t3", "t4", "t5", "t6"
    };

    return ( (_reg >= 0) &&
             (_reg < 32) ) ? names[_reg] : "?";
}
