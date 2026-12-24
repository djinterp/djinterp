/*******************************************************************************
* djinterp [jit]                                                      jit_mips.c
*
* djinterp MIPS (MIPS32 / MIPS64) JIT encoder - implementation (jit_mips.h).
*   Emitters assemble each instruction from its opcode/funct fields via three
* format encoders and emit one 32-bit little-endian word. Branch displacements
* are patched by the relocation at the top (PC-relative to the delay slot,
* scaled by 4), invoked by the label facility in jit.h. Callers add the delay
* slot after every branch and jump; nothing is inserted here.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/jit/c/jit_mips.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.16
*                                                            revised: 2026.12.23
*******************************************************************************/

#include "../../../../../inc/djinterp/modules/jit/c/jit_mips.h"  // corresponding header


//==============================================================================
// 1.  RELOCATION + FORMAT ENCODERS
//==============================================================================

/**
 * @brief Patches a branch's 16-bit offset so it reaches the target.
 *
 * @param[in,out] _buf     the buffer that holds the branch.
 * @param[in]     _at      the branch's offset in the buffer.
 * @param[in]     _target  the target's offset in the buffer.
 * @return 0 on success, or -1 when the displacement is misaligned or out of
 *         range, or the branch is not in the buffer.
 *
 * MIPS measures the offset from the delay slot, the branch plus 4, in words.
 */
static
int
d_jit_mips_reloc_branch(
    dj_jit_buffer* _buf,
    size_t         _at,
    size_t         _target
)
{
    long long disp = (long long)_target - (long long)(_at + 4);
    long long off = 0;
    uint32_t  w = 0;
    if (disp & 3)
    {
        return -1;
    }

    off = disp >> 2;
    if ( (off < -32768) ||
         (off > 32767) )
    {
        return -1;
    }

    if (d_jit_buffer_read_u32(_buf,
                              _at,
                              &w) != 0)
    {
        return -1;
    }

    w = (w & ~0xFFFFu) | ((uint32_t)off & 0xFFFFu);

    return d_jit_buffer_patch(_buf,
                              _at,
                              w,
                              4);
}

/**
 * @brief Says whether a value fits 16 signed bits.
 *
 * @param[in] _v  the value.
 * @return 1 when it fits, 0 when it does not.
 */
static
int
d_jit_mips_fits_imm16(
    int32_t _v
)
{
    return ( (_v >= -32768) &&
             (_v <= 32767) );
}

/**
 * @brief Assembles an R-type (SPECIAL) word.
 *
 * @param[in] _funct  the funct field.
 * @param[in] _rs     the rs register.
 * @param[in] _rt     the rt register.
 * @param[in] _rd     the rd register.
 * @param[in] _sa     the shift amount.
 * @return the word.
 */
static
uint32_t
d_jit_mips_r(
    uint32_t _funct,
    int      _rs,
    int      _rt,
    int      _rd,
    unsigned _sa
)
{
    // opcode 0 (SPECIAL) is implicit in the zero high bits

    return (((uint32_t)_rs & 0x1F) << 21)
         | (((uint32_t)_rt & 0x1F) << 16)
         | (((uint32_t)_rd & 0x1F) << 11)
         | ((_sa & 0x1Fu) << 6)
         | (_funct & 0x3Fu);
}

/**
 * @brief Assembles a SPECIAL2 word.
 *
 * @param[in] _funct  the funct field.
 * @param[in] _rs     the rs register.
 * @param[in] _rt     the rt register.
 * @param[in] _rd     the rd register.
 * @return the word.
 */
static
uint32_t
d_jit_mips_r2(
    uint32_t _funct,
    int      _rs,
    int      _rt,
    int      _rd
)
{
    return ((uint32_t)D_JIT_MIPS_OP_SPECIAL2 << 26)
         | (((uint32_t)_rs & 0x1F) << 21)
         | (((uint32_t)_rt & 0x1F) << 16)
         | (((uint32_t)_rd & 0x1F) << 11)
         | (_funct & 0x3Fu);
}

/**
 * @brief Assembles an I-type word.
 *
 * @param[in] _op   the primary opcode.
 * @param[in] _rs   the rs register.
 * @param[in] _rt   the rt register.
 * @param[in] _imm  the immediate; its low 16 bits are used.
 * @return the word.
 */
static
uint32_t
d_jit_mips_i(
    uint32_t _op,
    int      _rs,
    int      _rt,
    int32_t  _imm
)
{
    return ((_op & 0x3Fu) << 26)
         | (((uint32_t)_rs & 0x1F) << 21)
         | (((uint32_t)_rt & 0x1F) << 16)
         | ((uint32_t)_imm & 0xFFFFu);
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
d_jit_mips_emit_branch(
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
                                 d_jit_mips_reloc_branch);
}


//==============================================================================
// 2.  REGISTER ALU (R-TYPE)
//==============================================================================

/*
d_jit_mips_emit_add
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_ADD.
*/
int
d_jit_mips_emit_add(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_ADD,
                                       _rs,
                                       _rt,
                                       _rd,
                                       0));
}

/*
d_jit_mips_emit_addu
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_ADDU.
*/
int
d_jit_mips_emit_addu(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_ADDU,
                                       _rs,
                                       _rt,
                                       _rd,
                                       0));
}

/*
d_jit_mips_emit_sub
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_SUB.
*/
int
d_jit_mips_emit_sub(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_SUB,
                                       _rs,
                                       _rt,
                                       _rd,
                                       0));
}

/*
d_jit_mips_emit_subu
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_SUBU.
*/
int
d_jit_mips_emit_subu(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_SUBU,
                                       _rs,
                                       _rt,
                                       _rd,
                                       0));
}

/*
d_jit_mips_emit_and
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_AND.
*/
int
d_jit_mips_emit_and(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_AND,
                                       _rs,
                                       _rt,
                                       _rd,
                                       0));
}

/*
d_jit_mips_emit_or
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_OR.
*/
int
d_jit_mips_emit_or(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_OR,
                                       _rs,
                                       _rt,
                                       _rd,
                                       0));
}

/*
d_jit_mips_emit_xor
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_XOR.
*/
int
d_jit_mips_emit_xor(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_XOR,
                                       _rs,
                                       _rt,
                                       _rd,
                                       0));
}

/*
d_jit_mips_emit_nor
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_NOR.
*/
int
d_jit_mips_emit_nor(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_NOR,
                                       _rs,
                                       _rt,
                                       _rd,
                                       0));
}

/*
d_jit_mips_emit_slt
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_SLT.
*/
int
d_jit_mips_emit_slt(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_SLT,
                                       _rs,
                                       _rt,
                                       _rd,
                                       0));
}

/*
d_jit_mips_emit_sltu
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_SLTU.
*/
int
d_jit_mips_emit_sltu(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_SLTU,
                                       _rs,
                                       _rt,
                                       _rd,
                                       0));
}

/*
d_jit_mips_emit_mul
  A SPECIAL2 word: funct D_JIT_MIPS_FN_MUL.
*/
int
d_jit_mips_emit_mul(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r2(D_JIT_MIPS_FN_MUL,
                                        _rs,
                                        _rt,
                                        _rd));
}


//==============================================================================
// 3.  SHIFTS
//==============================================================================

/*
d_jit_mips_emit_sll
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_SLL. -1 when _sa exceeds 31.
*/
int
d_jit_mips_emit_sll(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    unsigned       _sa
)
{
    if (_sa > 31)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_SLL,
                                       0,
                                       _rt,
                                       _rd,
                                       _sa));
}

/*
d_jit_mips_emit_srl
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_SRL. -1 when _sa exceeds 31.
*/
int
d_jit_mips_emit_srl(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    unsigned       _sa
)
{
    if (_sa > 31)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_SRL,
                                       0,
                                       _rt,
                                       _rd,
                                       _sa));
}

/*
d_jit_mips_emit_sra
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_SRA. -1 when _sa exceeds 31.
*/
int
d_jit_mips_emit_sra(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    unsigned       _sa
)
{
    if (_sa > 31)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_SRA,
                                       0,
                                       _rt,
                                       _rd,
                                       _sa));
}

/*
d_jit_mips_emit_sllv
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_SLLV.
*/
int
d_jit_mips_emit_sllv(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    int            _rs
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_SLLV,
                                       _rs,
                                       _rt,
                                       _rd,
                                       0));
}

/*
d_jit_mips_emit_srlv
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_SRLV.
*/
int
d_jit_mips_emit_srlv(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    int            _rs
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_SRLV,
                                       _rs,
                                       _rt,
                                       _rd,
                                       0));
}

/*
d_jit_mips_emit_srav
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_SRAV.
*/
int
d_jit_mips_emit_srav(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    int            _rs
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_SRAV,
                                       _rs,
                                       _rt,
                                       _rd,
                                       0));
}


//==============================================================================
// 4.  MULTIPLY / DIVIDE (HI/LO)
//==============================================================================

/*
d_jit_mips_emit_mult
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_MULT.
*/
int
d_jit_mips_emit_mult(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _rt
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_MULT,
                                       _rs,
                                       _rt,
                                       0,
                                       0));
}

/*
d_jit_mips_emit_multu
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_MULTU.
*/
int
d_jit_mips_emit_multu(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _rt
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_MULTU,
                                       _rs,
                                       _rt,
                                       0,
                                       0));
}

/*
d_jit_mips_emit_div
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_DIV.
*/
int
d_jit_mips_emit_div(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _rt
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_DIV,
                                       _rs,
                                       _rt,
                                       0,
                                       0));
}

/*
d_jit_mips_emit_divu
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_DIVU.
*/
int
d_jit_mips_emit_divu(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _rt
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_DIVU,
                                       _rs,
                                       _rt,
                                       0,
                                       0));
}

/*
d_jit_mips_emit_mfhi
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_MFHI.
*/
int
d_jit_mips_emit_mfhi(
    dj_jit_buffer* _buf,
    int            _rd
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_MFHI,
                                       0,
                                       0,
                                       _rd,
                                       0));
}

/*
d_jit_mips_emit_mflo
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_MFLO.
*/
int
d_jit_mips_emit_mflo(
    dj_jit_buffer* _buf,
    int            _rd
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_MFLO,
                                       0,
                                       0,
                                       _rd,
                                       0));
}


//==============================================================================
// 5.  REGISTER-IMMEDIATE (I-TYPE)
//==============================================================================

/*
d_jit_mips_emit_addi
  An I-type word: opcode D_JIT_MIPS_OP_ADDI. -1 when _imm does not fit 16 signed
bits.
*/
int
d_jit_mips_emit_addi(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _rs,
    int32_t        _imm
)
{
    if (!d_jit_mips_fits_imm16(_imm))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_i(D_JIT_MIPS_OP_ADDI,
                                       _rs,
                                       _rt,
                                       _imm));
}

/*
d_jit_mips_emit_addiu
  An I-type word: opcode D_JIT_MIPS_OP_ADDIU. -1 when _imm does not fit 16
signed bits.
*/
int
d_jit_mips_emit_addiu(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _rs,
    int32_t        _imm
)
{
    if (!d_jit_mips_fits_imm16(_imm))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_i(D_JIT_MIPS_OP_ADDIU,
                                       _rs,
                                       _rt,
                                       _imm));
}

/*
d_jit_mips_emit_slti
  An I-type word: opcode D_JIT_MIPS_OP_SLTI. -1 when _imm does not fit 16 signed
bits.
*/
int
d_jit_mips_emit_slti(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _rs,
    int32_t        _imm
)
{
    if (!d_jit_mips_fits_imm16(_imm))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_i(D_JIT_MIPS_OP_SLTI,
                                       _rs,
                                       _rt,
                                       _imm));
}

/*
d_jit_mips_emit_sltiu
  An I-type word: opcode D_JIT_MIPS_OP_SLTIU. -1 when _imm does not fit 16
signed bits.
*/
int
d_jit_mips_emit_sltiu(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _rs,
    int32_t        _imm
)
{
    if (!d_jit_mips_fits_imm16(_imm))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_i(D_JIT_MIPS_OP_SLTIU,
                                       _rs,
                                       _rt,
                                       _imm));
}

/*
d_jit_mips_emit_andi
  An I-type word: opcode D_JIT_MIPS_OP_ANDI.
*/
int
d_jit_mips_emit_andi(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _rs,
    uint32_t       _imm
)
{
    if (_imm > 0xFFFFu)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_i(D_JIT_MIPS_OP_ANDI,
                                       _rs,
                                       _rt,
                                       (int32_t)_imm));
}

/*
d_jit_mips_emit_ori
  An I-type word: opcode D_JIT_MIPS_OP_ORI.
*/
int
d_jit_mips_emit_ori(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _rs,
    uint32_t       _imm
)
{
    if (_imm > 0xFFFFu)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_i(D_JIT_MIPS_OP_ORI,
                                       _rs,
                                       _rt,
                                       (int32_t)_imm));
}

/*
d_jit_mips_emit_xori
  An I-type word: opcode D_JIT_MIPS_OP_XORI.
*/
int
d_jit_mips_emit_xori(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _rs,
    uint32_t       _imm
)
{
    if (_imm > 0xFFFFu)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_i(D_JIT_MIPS_OP_XORI,
                                       _rs,
                                       _rt,
                                       (int32_t)_imm));
}

/*
d_jit_mips_emit_lui
  An I-type word: opcode D_JIT_MIPS_OP_LUI.
*/
int
d_jit_mips_emit_lui(
    dj_jit_buffer* _buf,
    int            _rt,
    uint32_t       _imm16
)
{
    if (_imm16 > 0xFFFFu)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_i(D_JIT_MIPS_OP_LUI,
                                       0,
                                       _rt,
                                       (int32_t)_imm16));
}


//==============================================================================
// 6.  LOADS / STORES
//==============================================================================

/*
d_jit_mips_emit_lb
  An I-type word: opcode D_JIT_MIPS_OP_LB. -1 when _off does not fit 16 signed
bits.
*/
int
d_jit_mips_emit_lb(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _base,
    int32_t        _off
)
{
    if (!d_jit_mips_fits_imm16(_off))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_i(D_JIT_MIPS_OP_LB,
                                       _base,
                                       _rt,
                                       _off));
}

/*
d_jit_mips_emit_lh
  An I-type word: opcode D_JIT_MIPS_OP_LH. -1 when _off does not fit 16 signed
bits.
*/
int
d_jit_mips_emit_lh(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _base,
    int32_t        _off
)
{
    if (!d_jit_mips_fits_imm16(_off))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_i(D_JIT_MIPS_OP_LH,
                                       _base,
                                       _rt,
                                       _off));
}

/*
d_jit_mips_emit_lw
  An I-type word: opcode D_JIT_MIPS_OP_LW. -1 when _off does not fit 16 signed
bits.
*/
int
d_jit_mips_emit_lw(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _base,
    int32_t        _off
)
{
    if (!d_jit_mips_fits_imm16(_off))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_i(D_JIT_MIPS_OP_LW,
                                       _base,
                                       _rt,
                                       _off));
}

/*
d_jit_mips_emit_lbu
  An I-type word: opcode D_JIT_MIPS_OP_LBU. -1 when _off does not fit 16 signed
bits.
*/
int
d_jit_mips_emit_lbu(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _base,
    int32_t        _off
)
{
    if (!d_jit_mips_fits_imm16(_off))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_i(D_JIT_MIPS_OP_LBU,
                                       _base,
                                       _rt,
                                       _off));
}

/*
d_jit_mips_emit_lhu
  An I-type word: opcode D_JIT_MIPS_OP_LHU. -1 when _off does not fit 16 signed
bits.
*/
int
d_jit_mips_emit_lhu(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _base,
    int32_t        _off
)
{
    if (!d_jit_mips_fits_imm16(_off))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_i(D_JIT_MIPS_OP_LHU,
                                       _base,
                                       _rt,
                                       _off));
}

/*
d_jit_mips_emit_sb
  An I-type word: opcode D_JIT_MIPS_OP_SB. -1 when _off does not fit 16 signed
bits.
*/
int
d_jit_mips_emit_sb(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _base,
    int32_t        _off
)
{
    if (!d_jit_mips_fits_imm16(_off))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_i(D_JIT_MIPS_OP_SB,
                                       _base,
                                       _rt,
                                       _off));
}

/*
d_jit_mips_emit_sh
  An I-type word: opcode D_JIT_MIPS_OP_SH. -1 when _off does not fit 16 signed
bits.
*/
int
d_jit_mips_emit_sh(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _base,
    int32_t        _off
)
{
    if (!d_jit_mips_fits_imm16(_off))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_i(D_JIT_MIPS_OP_SH,
                                       _base,
                                       _rt,
                                       _off));
}

/*
d_jit_mips_emit_sw
  An I-type word: opcode D_JIT_MIPS_OP_SW. -1 when _off does not fit 16 signed
bits.
*/
int
d_jit_mips_emit_sw(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _base,
    int32_t        _off
)
{
    if (!d_jit_mips_fits_imm16(_off))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_i(D_JIT_MIPS_OP_SW,
                                       _base,
                                       _rt,
                                       _off));
}


//==============================================================================
// 7.  BRANCHES (PC-RELATIVE)
//==============================================================================

/*
d_jit_mips_emit_beq
  An I-type branch, opcode D_JIT_MIPS_OP_BEQ, linked to the label.
*/
int
d_jit_mips_emit_beq(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _rt,
    dj_jit_label*  _t
)
{
    return d_jit_mips_emit_branch(_buf,
                                  d_jit_mips_i(D_JIT_MIPS_OP_BEQ,
                                               _rs,
                                               _rt,
                                               0),
                                  _t);
}

/*
d_jit_mips_emit_bne
  An I-type branch, opcode D_JIT_MIPS_OP_BNE, linked to the label.
*/
int
d_jit_mips_emit_bne(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _rt,
    dj_jit_label*  _t
)
{
    return d_jit_mips_emit_branch(_buf,
                                  d_jit_mips_i(D_JIT_MIPS_OP_BNE,
                                               _rs,
                                               _rt,
                                               0),
                                  _t);
}

/*
d_jit_mips_emit_blez
  An I-type branch, opcode D_JIT_MIPS_OP_BLEZ, linked to the label.
*/
int
d_jit_mips_emit_blez(
    dj_jit_buffer* _buf,
    int            _rs,
    dj_jit_label*  _t
)
{
    return d_jit_mips_emit_branch(_buf,
                                  d_jit_mips_i(D_JIT_MIPS_OP_BLEZ,
                                               _rs,
                                               0,
                                               0),
                                  _t);
}

/*
d_jit_mips_emit_bgtz
  An I-type branch, opcode D_JIT_MIPS_OP_BGTZ, linked to the label.
*/
int
d_jit_mips_emit_bgtz(
    dj_jit_buffer* _buf,
    int            _rs,
    dj_jit_label*  _t
)
{
    return d_jit_mips_emit_branch(_buf,
                                  d_jit_mips_i(D_JIT_MIPS_OP_BGTZ,
                                               _rs,
                                               0,
                                               0),
                                  _t);
}

/*
d_jit_mips_emit_bltz
  An I-type branch, opcode D_JIT_MIPS_OP_REGIMM, linked to the label.
*/
int
d_jit_mips_emit_bltz(
    dj_jit_buffer* _buf,
    int            _rs,
    dj_jit_label*  _t
)
{
    return d_jit_mips_emit_branch(_buf,
                                  d_jit_mips_i(D_JIT_MIPS_OP_REGIMM,
                                               _rs,
                                               D_JIT_MIPS_RT_BLTZ,
                                               0),
                                  _t);
}

/*
d_jit_mips_emit_bgez
  An I-type branch, opcode D_JIT_MIPS_OP_REGIMM, linked to the label.
*/
int
d_jit_mips_emit_bgez(
    dj_jit_buffer* _buf,
    int            _rs,
    dj_jit_label*  _t
)
{
    return d_jit_mips_emit_branch(_buf,
                                  d_jit_mips_i(D_JIT_MIPS_OP_REGIMM,
                                               _rs,
                                               D_JIT_MIPS_RT_BGEZ,
                                               0),
                                  _t);
}

/*
d_jit_mips_emit_beqz
  An I-type branch, opcode D_JIT_MIPS_OP_BEQ, linked to the label.
*/
int
d_jit_mips_emit_beqz(
    dj_jit_buffer* _buf,
    int            _rs,
    dj_jit_label*  _t
)
{
    return d_jit_mips_emit_branch(_buf,
                                  d_jit_mips_i(D_JIT_MIPS_OP_BEQ,
                                               _rs,
                                               0,
                                               0),
                                  _t);
}

/*
d_jit_mips_emit_bnez
  An I-type branch, opcode D_JIT_MIPS_OP_BNE, linked to the label.
*/
int
d_jit_mips_emit_bnez(
    dj_jit_buffer* _buf,
    int            _rs,
    dj_jit_label*  _t
)
{
    return d_jit_mips_emit_branch(_buf,
                                  d_jit_mips_i(D_JIT_MIPS_OP_BNE,
                                               _rs,
                                               0,
                                               0),
                                  _t);
}

/*
d_jit_mips_emit_b
  An I-type branch, opcode D_JIT_MIPS_OP_BEQ, linked to the label.
*/
int
d_jit_mips_emit_b(
    dj_jit_buffer* _buf,
    dj_jit_label*  _t
)
{
    return d_jit_mips_emit_branch(_buf,
                                  d_jit_mips_i(D_JIT_MIPS_OP_BEQ,
                                               0,
                                               0,
                                               0),
                                  _t);
}

/*
d_jit_mips_emit_bal
  An I-type branch, opcode D_JIT_MIPS_OP_REGIMM, linked to the label.
*/
int
d_jit_mips_emit_bal(
    dj_jit_buffer* _buf,
    dj_jit_label*  _t
)
{
    return d_jit_mips_emit_branch(_buf,
                                  d_jit_mips_i(D_JIT_MIPS_OP_REGIMM,
                                               0,
                                               D_JIT_MIPS_RT_BGEZAL,
                                               0),
                                  _t);
}


//==============================================================================
// 8.  JUMPS
//==============================================================================

/*
d_jit_mips_emit_jr
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_JR.
*/
int
d_jit_mips_emit_jr(
    dj_jit_buffer* _buf,
    int            _rs
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_JR,
                                       _rs,
                                       0,
                                       0,
                                       0));
}

/*
d_jit_mips_emit_jalr
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_JALR.
*/
int
d_jit_mips_emit_jalr(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_JALR,
                                       _rs,
                                       0,
                                       _rd,
                                       0));
}

/*
d_jit_mips_emit_j
  The J-type word: opcode D_JIT_MIPS_OP_J, the target's bits 27-2 in the index;
the region bits come from the delay slot's address.
*/
int
d_jit_mips_emit_j(
    dj_jit_buffer* _buf,
    uint32_t       _target_addr
)
{
    // an instruction is at a multiple of 4
    if ((_target_addr & 3u) != 0u)
    {
        return -1;
    }

    uint32_t w = ((uint32_t)D_JIT_MIPS_OP_J << 26)
               | ((_target_addr >> 2) & 0x3FFFFFFu);

    return d_jit_emit_u32(_buf,
                          w);
}

/*
d_jit_mips_emit_jal
  The J-type word: opcode D_JIT_MIPS_OP_JAL, the target's bits 27-2 in the
index; the region bits come from the delay slot's address.
*/
int
d_jit_mips_emit_jal(
    dj_jit_buffer* _buf,
    uint32_t       _target_addr
)
{
    // an instruction is at a multiple of 4
    if ((_target_addr & 3u) != 0u)
    {
        return -1;
    }

    uint32_t w = ((uint32_t)D_JIT_MIPS_OP_JAL << 26)
               | ((_target_addr >> 2) & 0x3FFFFFFu);

    return d_jit_emit_u32(_buf,
                          w);
}


//==============================================================================
// 9.  PSEUDO-INSTRUCTIONS
//==============================================================================

/*
d_jit_mips_emit_nop
  The word 0x00000000u.
*/
int
d_jit_mips_emit_nop(
    dj_jit_buffer* _buf
)
{
    return d_jit_emit_u32(_buf,
                          0x00000000u);   // sll zero, zero, 0
}

/*
d_jit_mips_emit_move
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_ADDU.
*/
int
d_jit_mips_emit_move(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_ADDU,
                                       _rs,
                                       0,
                                       _rd,
                                       0));
}

/*
d_jit_mips_emit_li
  ori from zero when the high half is 0; addiu from zero when the value is a
negative 16-bit one, which addiu sign-extends; otherwise lui with the high half,
then ori with the low half unless it is 0.
*/
int
d_jit_mips_emit_li(
    dj_jit_buffer* _buf,
    int            _rt,
    int32_t        _imm
)
{
    uint32_t u  = (uint32_t)_imm;
    uint32_t hi = u >> 16;
    uint32_t lo = u & 0xFFFFu;
    if (hi == 0u)  // 0 .. 0xFFFF: ori
    {

        return d_jit_emit_u32(_buf,
                              d_jit_mips_i(D_JIT_MIPS_OP_ORI,
                                           D_JIT_MIPS_REG_ZERO,
                                           _rt,
                                           (int32_t)lo));
    }

    if ( (hi == 0xFFFFu) &&
         (lo & 0x8000u) )  // negative fits addiu
    {

        return d_jit_emit_u32(_buf,
                              d_jit_mips_i(D_JIT_MIPS_OP_ADDIU,
                                           D_JIT_MIPS_REG_ZERO,
                                           _rt,
                                           (int32_t)(int16_t)lo));
    }

    if (d_jit_emit_u32(_buf,
                       d_jit_mips_i(D_JIT_MIPS_OP_LUI,
                                    D_JIT_MIPS_REG_ZERO,
                                    _rt,
                                    (int32_t)hi)) != 0)
    {
        return -1;
    }

    if (lo == 0u)
    {
        return 0;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_i(D_JIT_MIPS_OP_ORI,
                                       _rt,
                                       _rt,
                                       (int32_t)lo));
}


//==============================================================================
// 10. MIPS64-ONLY (INVALID ON MIPS32)
//==============================================================================

/*
d_jit_mips_emit_dadd
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_DADD.
*/
int
d_jit_mips_emit_dadd(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_DADD,
                                       _rs,
                                       _rt,
                                       _rd,
                                       0));
}

/*
d_jit_mips_emit_daddu
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_DADDU.
*/
int
d_jit_mips_emit_daddu(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_DADDU,
                                       _rs,
                                       _rt,
                                       _rd,
                                       0));
}

/*
d_jit_mips_emit_dsub
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_DSUB.
*/
int
d_jit_mips_emit_dsub(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_DSUB,
                                       _rs,
                                       _rt,
                                       _rd,
                                       0));
}

/*
d_jit_mips_emit_dsubu
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_DSUBU.
*/
int
d_jit_mips_emit_dsubu(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs,
    int            _rt
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_DSUBU,
                                       _rs,
                                       _rt,
                                       _rd,
                                       0));
}

/*
d_jit_mips_emit_daddiu
  An I-type word: opcode D_JIT_MIPS_OP_DADDIU. -1 when _imm does not fit 16
signed bits.
*/
int
d_jit_mips_emit_daddiu(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _rs,
    int32_t        _imm
)
{
    if (!d_jit_mips_fits_imm16(_imm))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_i(D_JIT_MIPS_OP_DADDIU,
                                       _rs,
                                       _rt,
                                       _imm));
}

/*
d_jit_mips_emit_dsll
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_DSLL. -1 when _sa exceeds 31.
*/
int
d_jit_mips_emit_dsll(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    unsigned       _sa
)
{
    if (_sa > 31)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_DSLL,
                                       0,
                                       _rt,
                                       _rd,
                                       _sa));
}

/*
d_jit_mips_emit_dsrl
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_DSRL. -1 when _sa exceeds 31.
*/
int
d_jit_mips_emit_dsrl(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    unsigned       _sa
)
{
    if (_sa > 31)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_DSRL,
                                       0,
                                       _rt,
                                       _rd,
                                       _sa));
}

/*
d_jit_mips_emit_dsra
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_DSRA. -1 when _sa exceeds 31.
*/
int
d_jit_mips_emit_dsra(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    unsigned       _sa
)
{
    if (_sa > 31)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_DSRA,
                                       0,
                                       _rt,
                                       _rd,
                                       _sa));
}

/*
d_jit_mips_emit_dsll32
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_DSLL32. -1 when _sa exceeds 31.
*/
int
d_jit_mips_emit_dsll32(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    unsigned       _sa
)
{
    if (_sa > 31)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_DSLL32,
                                       0,
                                       _rt,
                                       _rd,
                                       _sa));
}

/*
d_jit_mips_emit_dsrl32
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_DSRL32. -1 when _sa exceeds 31.
*/
int
d_jit_mips_emit_dsrl32(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    unsigned       _sa
)
{
    if (_sa > 31)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_DSRL32,
                                       0,
                                       _rt,
                                       _rd,
                                       _sa));
}

/*
d_jit_mips_emit_dsra32
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_DSRA32. -1 when _sa exceeds 31.
*/
int
d_jit_mips_emit_dsra32(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    unsigned       _sa
)
{
    if (_sa > 31)
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_DSRA32,
                                       0,
                                       _rt,
                                       _rd,
                                       _sa));
}

/*
d_jit_mips_emit_dsllv
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_DSLLV.
*/
int
d_jit_mips_emit_dsllv(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    int            _rs
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_DSLLV,
                                       _rs,
                                       _rt,
                                       _rd,
                                       0));
}

/*
d_jit_mips_emit_dsrlv
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_DSRLV.
*/
int
d_jit_mips_emit_dsrlv(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    int            _rs
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_DSRLV,
                                       _rs,
                                       _rt,
                                       _rd,
                                       0));
}

/*
d_jit_mips_emit_dsrav
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_DSRAV.
*/
int
d_jit_mips_emit_dsrav(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rt,
    int            _rs
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_DSRAV,
                                       _rs,
                                       _rt,
                                       _rd,
                                       0));
}

/*
d_jit_mips_emit_dmult
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_DMULT.
*/
int
d_jit_mips_emit_dmult(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _rt
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_DMULT,
                                       _rs,
                                       _rt,
                                       0,
                                       0));
}

/*
d_jit_mips_emit_dmultu
  An R-type (SPECIAL) word: funct D_JIT_MIPS_FN_DMULTU.
*/
int
d_jit_mips_emit_dmultu(
    dj_jit_buffer* _buf,
    int            _rs,
    int            _rt
)
{
    return d_jit_emit_u32(_buf,
                          d_jit_mips_r(D_JIT_MIPS_FN_DMULTU,
                                       _rs,
                                       _rt,
                                       0,
                                       0));
}

/*
d_jit_mips_emit_ld
  An I-type word: opcode D_JIT_MIPS_OP_LD. -1 when _off does not fit 16 signed
bits.
*/
int
d_jit_mips_emit_ld(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _base,
    int32_t        _off
)
{
    if (!d_jit_mips_fits_imm16(_off))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_i(D_JIT_MIPS_OP_LD,
                                       _base,
                                       _rt,
                                       _off));
}

/*
d_jit_mips_emit_sd
  An I-type word: opcode D_JIT_MIPS_OP_SD. -1 when _off does not fit 16 signed
bits.
*/
int
d_jit_mips_emit_sd(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _base,
    int32_t        _off
)
{
    if (!d_jit_mips_fits_imm16(_off))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_i(D_JIT_MIPS_OP_SD,
                                       _base,
                                       _rt,
                                       _off));
}

/*
d_jit_mips_emit_lwu
  An I-type word: opcode D_JIT_MIPS_OP_LWU. -1 when _off does not fit 16 signed
bits.
*/
int
d_jit_mips_emit_lwu(
    dj_jit_buffer* _buf,
    int            _rt,
    int            _base,
    int32_t        _off
)
{
    if (!d_jit_mips_fits_imm16(_off))
    {
        return -1;
    }

    return d_jit_emit_u32(_buf,
                          d_jit_mips_i(D_JIT_MIPS_OP_LWU,
                                       _base,
                                       _rt,
                                       _off));
}


//==============================================================================
// 11. DIAGNOSTICS
//==============================================================================

/*
d_jit_mips_reg_name
  The name from a table of the ABI names of the 32 registers, indexed by the
number; "?" outside it.
*/
const char*
d_jit_mips_reg_name(
    int _reg
)
{
    static const char* const names[32] = {
        "zero", "at", "v0", "v1", "a0", "a1", "a2", "a3",
        "t0",   "t1", "t2", "t3", "t4", "t5", "t6", "t7",
        "s0",   "s1", "s2", "s3", "s4", "s5", "s6", "s7",
        "t8",   "t9", "k0", "k1", "gp", "sp", "fp", "ra"
    };

    return ( (_reg >= 0) &&
             (_reg < 32) ) ? names[_reg] : "?";
}
