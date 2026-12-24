/*******************************************************************************
* djinterp [jit]                                                     jit_sparc.c
*
* djinterp SPARC (V8 / V9) JIT encoder - implementation (jit_sparc.h).
*   SPARC instructions are big-endian, so d_jit_sparc_emit_word writes the word
* most-significant-byte first via the byte primitive (correct on any host),
* rather than the buffer's little-endian u32 helper. The relocations patch
* branch displacements (Bicc disp22, BPcc disp19, call disp30), each relative
* to the branch and scaled by 4, with big-endian read-modify-write. Control
* transfers have delay slots, which the caller fills.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/jit/c/jit_sparc.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.16
*                                                            revised: 2026.12.23
*******************************************************************************/

#include "../../../../../inc/djinterp/modules/jit/c/jit_sparc.h"  // corresponding header


//==============================================================================
// 1.  BIG-ENDIAN EMIT + RELOCATIONS + FORM ENCODERS
//==============================================================================

/**
 * @brief Appends one instruction word, big-endian.
 *
 * @param[in,out] _buf  the buffer.
 * @param[in]     _w    the word.
 * @return 0 on success, or -1 when the word cannot be appended.
 */
static
int
d_jit_sparc_emit_word(
    dj_jit_buffer* _buf,
    uint32_t       _w
)
{
    if (d_jit_emit_u8(_buf,
                      (unsigned char)(_w >> 24)) != 0)
    {
        return -1;
    }

    if (d_jit_emit_u8(_buf,
                      (unsigned char)(_w >> 16)) != 0)
    {
        return -1;
    }

    if (d_jit_emit_u8(_buf,
                      (unsigned char)(_w >> 8))  != 0)
    {
        return -1;
    }

    return d_jit_emit_u8(_buf,
                         (unsigned char)_w);
}

/**
 * @brief Patches a branch's displacement field, big-endian.
 *
 * @param[in,out] _buf   the buffer that holds the branch.
 * @param[in]     _at    the branch's offset in the buffer.
 * @param[in]     _mask  the field's bits in the word.
 * @param[in]     _off   the displacement, in words.
 * @param[in]     _lo    the least it may be.
 * @param[in]     _hi    the most it may be.
 * @return 0 on success, or -1 when the displacement is out of range or the
 *         branch is not in the buffer.
 *
 * Read, masked and written back whole; the three relocations share it.
 */
static
int
d_jit_sparc_patch_disp(
    dj_jit_buffer* _buf,
    size_t         _at,
    uint32_t       _mask,
    long long      _off,
    long long      _lo,
    long long      _hi
)
{
    uint32_t w = 0;
    if ( (_off < _lo) ||
         (_off > _hi) )
    {
        return -1;
    }

    if (_at + 4 > _buf->size)
    {
        return -1;
    }

    w = ((uint32_t)_buf->code[_at]     << 24)
      | ((uint32_t)_buf->code[_at + 1] << 16)
      | ((uint32_t)_buf->code[_at + 2] << 8)
      |  (uint32_t)_buf->code[_at + 3];
    w = (w & ~_mask) | ((uint32_t)_off & _mask);
    _buf->code[_at]     = (unsigned char)(w >> 24);
    _buf->code[_at + 1] = (unsigned char)(w >> 16);
    _buf->code[_at + 2] = (unsigned char)(w >> 8);
    _buf->code[_at + 3] = (unsigned char)w;

    return 0;
}

/**
 * @brief Patches a Bicc's 22-bit displacement (about 8 MB either way) so it
 *        reaches the target.
 *
 * @param[in,out] _buf     the buffer that holds the branch.
 * @param[in]     _at      the branch's offset in the buffer.
 * @param[in]     _target  the target's offset in the buffer.
 * @return 0 on success, or -1 when the displacement is misaligned or out of
 *         range, or the branch is not in the buffer.
 *
 * Measured from the branch itself, in words.
 */
static
int
d_jit_sparc_reloc_disp22(
    dj_jit_buffer* _buf,
    size_t         _at,
    size_t         _target
)
{
    long long disp = (long long)_target - (long long)_at;
    if (disp & 3)
    {
        return -1;
    }

    return d_jit_sparc_patch_disp(_buf,
                                  _at,
                                  0x003FFFFFu,
                                  disp >> 2,
                                  -2097152,
                                  2097151);
}

/**
 * @brief Patches a BPcc's 19-bit displacement (about 1 MB either way) so it
 *        reaches the target.
 *
 * @param[in,out] _buf     the buffer that holds the branch.
 * @param[in]     _at      the branch's offset in the buffer.
 * @param[in]     _target  the target's offset in the buffer.
 * @return 0 on success, or -1 when the displacement is misaligned or out of
 *         range, or the branch is not in the buffer.
 *
 * Measured from the branch itself, in words.
 */
static
int
d_jit_sparc_reloc_disp19(
    dj_jit_buffer* _buf,
    size_t         _at,
    size_t         _target
)
{
    long long disp = (long long)_target - (long long)_at;
    if (disp & 3)
    {
        return -1;
    }

    return d_jit_sparc_patch_disp(_buf,
                                  _at,
                                  0x0007FFFFu,
                                  disp >> 2,
                                  -262144,
                                  262143);
}

/**
 * @brief Patches a call's 30-bit displacement (about 2 GB either way) so it
 *        reaches the target.
 *
 * @param[in,out] _buf     the buffer that holds the branch.
 * @param[in]     _at      the branch's offset in the buffer.
 * @param[in]     _target  the target's offset in the buffer.
 * @return 0 on success, or -1 when the displacement is misaligned or out of
 *         range, or the branch is not in the buffer.
 *
 * Measured from the call itself, in words.
 */
static
int
d_jit_sparc_reloc_disp30(
    dj_jit_buffer* _buf,
    size_t         _at,
    size_t         _target
)
{
    long long disp = (long long)_target - (long long)_at;
    if (disp & 3)
    {
        return -1;
    }

    return d_jit_sparc_patch_disp(_buf,
                                  _at,
                                  0x3FFFFFFFu,
                                  disp >> 2,
                                  -536870912,
                                  536870911);
}

/**
 * @brief Says whether a value fits 13 signed bits.
 *
 * @param[in] _v  the value.
 * @return 1 when it fits, 0 when it does not.
 */
static
int
d_jit_sparc_fits_simm13(
    int32_t _v
)
{
    return ( (_v >= -4096) &&
             (_v <= 4095) );
}

/**
 * @brief Assembles a format-3 word, register form.
 *
 * @param[in] _op   the format selector: 2 for arithmetic, 3 for loads and
 *                  stores.
 * @param[in] _rd   the rd register.
 * @param[in] _op3  op3, the operation.
 * @param[in] _rs1  the rs1 register.
 * @param[in] _rs2  the rs2 register.
 * @return the word.
 */
static
uint32_t
d_jit_sparc_f3r(
    uint32_t _op,
    int      _rd,
    uint32_t _op3,
    int      _rs1,
    int      _rs2
)
{
    return (_op << 30)
         | (((uint32_t)_rd  & 0x1F) << 25)
         | ((_op3 & 0x3Fu) << 19)
         | (((uint32_t)_rs1 & 0x1F) << 14)
         |  ((uint32_t)_rs2 & 0x1F);
}

/**
 * @brief Assembles a format-3 word, immediate form.
 *
 * @param[in] _op   the format selector: 2 for arithmetic, 3 for loads and
 *                  stores.
 * @param[in] _rd   the rd register.
 * @param[in] _op3  op3, the operation.
 * @param[in] _rs1  the rs1 register.
 * @param[in] _imm  the immediate; its low 13 bits are used.
 * @return the word.
 */
static
uint32_t
d_jit_sparc_f3i(
    uint32_t _op,
    int      _rd,
    uint32_t _op3,
    int      _rs1,
    int32_t  _imm
)
{
    return (_op << 30)
         | (((uint32_t)_rd  & 0x1F) << 25)
         | ((_op3 & 0x3Fu) << 19)
         | (((uint32_t)_rs1 & 0x1F) << 14)
         | (1u << 13)
         |  ((uint32_t)_imm & 0x1FFFu);
}

/**
 * @brief Assembles a shift word (op 2).
 *
 * @param[in] _op3  op3, the shift.
 * @param[in] _rd   the rd register.
 * @param[in] _rs1  the rs1 register.
 * @param[in] _x    the x bit: 1 for a 64-bit shift.
 * @param[in] _i    the i bit: 1 for an immediate count.
 * @param[in] _pay  the count, or rs2; its low 6 bits are used.
 * @return the word.
 */
static
uint32_t
d_jit_sparc_shift(
    uint32_t _op3,
    int      _rd,
    int      _rs1,
    unsigned _x,
    unsigned _i,
    uint32_t _pay
)
{
    return (2u << 30)
         | (((uint32_t)_rd  & 0x1F) << 25)
         | ((_op3 & 0x3Fu) << 19)
         | (((uint32_t)_rs1 & 0x1F) << 14)
         | ((_i & 1u) << 13)
         | ((_x & 1u) << 12)
         |  (_pay & 0x3Fu);
}

/**
 * @brief Assembles a sethi word.
 *
 * @param[in] _rd     the rd register.
 * @param[in] _imm22  the 22 high bits.
 * @return the word.
 */
static
uint32_t
d_jit_sparc_sethi_w(
    int      _rd,
    uint32_t _imm22
)
{
    return (((uint32_t)_rd & 0x1F) << 25) | (4u << 22) | (_imm22 & 0x3FFFFFu);
}

/**
 * @brief Emits a branch word, then records the label's reference to it.
 *
 * @param[in,out] _buf   the buffer.
 * @param[in]     _word  the branch word, its displacement zero.
 * @param[in]     _fn    the relocation that patches the word.
 * @param[in,out] _t     the label.
 * @return 0 on success, or -1 when the word cannot be appended or linked to its
 *         label.
 */
static
int
d_jit_sparc_br(
    dj_jit_buffer*  _buf,
    uint32_t        _word,
    dj_jit_reloc_fn _fn,
    dj_jit_label*   _t
)
{
    size_t at = _buf->size;
    if (d_jit_sparc_emit_word(_buf,
                              _word) != 0)
    {
        return -1;
    }

    return d_jit_label_reference(_buf,
                                 _t,
                                 at,
                                 _fn);
}


//==============================================================================
// 2.  ARITHMETIC / LOGICAL
//==============================================================================

/*
d_jit_sparc_emit_add
  A format-3 word, register form: op 2, op3 0.
*/
int
d_jit_sparc_emit_add(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 0,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_addcc
  A format-3 word, register form: op 2, op3 16.
*/
int
d_jit_sparc_emit_addcc(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 16,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_addx
  A format-3 word, register form: op 2, op3 8.
*/
int
d_jit_sparc_emit_addx(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 8,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_addxcc
  A format-3 word, register form: op 2, op3 24.
*/
int
d_jit_sparc_emit_addxcc(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 24,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_sub
  A format-3 word, register form: op 2, op3 4.
*/
int
d_jit_sparc_emit_sub(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 4,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_subcc
  A format-3 word, register form: op 2, op3 20.
*/
int
d_jit_sparc_emit_subcc(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 20,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_subx
  A format-3 word, register form: op 2, op3 12.
*/
int
d_jit_sparc_emit_subx(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 12,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_subxcc
  A format-3 word, register form: op 2, op3 28.
*/
int
d_jit_sparc_emit_subxcc(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 28,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_and
  A format-3 word, register form: op 2, op3 1.
*/
int
d_jit_sparc_emit_and(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 1,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_andcc
  A format-3 word, register form: op 2, op3 17.
*/
int
d_jit_sparc_emit_andcc(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 17,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_andn
  A format-3 word, register form: op 2, op3 5.
*/
int
d_jit_sparc_emit_andn(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 5,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_andncc
  A format-3 word, register form: op 2, op3 21.
*/
int
d_jit_sparc_emit_andncc(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 21,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_or
  A format-3 word, register form: op 2, op3 2.
*/
int
d_jit_sparc_emit_or(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 2,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_orcc
  A format-3 word, register form: op 2, op3 18.
*/
int
d_jit_sparc_emit_orcc(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 18,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_orn
  A format-3 word, register form: op 2, op3 6.
*/
int
d_jit_sparc_emit_orn(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 6,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_orncc
  A format-3 word, register form: op 2, op3 22.
*/
int
d_jit_sparc_emit_orncc(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 22,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_xor
  A format-3 word, register form: op 2, op3 3.
*/
int
d_jit_sparc_emit_xor(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 3,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_xorcc
  A format-3 word, register form: op 2, op3 19.
*/
int
d_jit_sparc_emit_xorcc(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 19,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_xnor
  A format-3 word, register form: op 2, op3 7.
*/
int
d_jit_sparc_emit_xnor(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 7,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_xnorcc
  A format-3 word, register form: op 2, op3 23.
*/
int
d_jit_sparc_emit_xnorcc(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 23,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_addi
  A format-3 word, immediate form: op 2, op3 0. -1 when _imm does not fit 13
signed bits.
*/
int
d_jit_sparc_emit_addi(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_sparc_fits_simm13(_imm))
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3i(2,
                                                 _rd,
                                                 0,
                                                 _rs1,
                                                 _imm));
}

/*
d_jit_sparc_emit_subi
  A format-3 word, immediate form: op 2, op3 4. -1 when _imm does not fit 13
signed bits.
*/
int
d_jit_sparc_emit_subi(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_sparc_fits_simm13(_imm))
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3i(2,
                                                 _rd,
                                                 4,
                                                 _rs1,
                                                 _imm));
}

/*
d_jit_sparc_emit_andi
  A format-3 word, immediate form: op 2, op3 1. -1 when _imm does not fit 13
signed bits.
*/
int
d_jit_sparc_emit_andi(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_sparc_fits_simm13(_imm))
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3i(2,
                                                 _rd,
                                                 1,
                                                 _rs1,
                                                 _imm));
}

/*
d_jit_sparc_emit_ori
  A format-3 word, immediate form: op 2, op3 2. -1 when _imm does not fit 13
signed bits.
*/
int
d_jit_sparc_emit_ori(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_sparc_fits_simm13(_imm))
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3i(2,
                                                 _rd,
                                                 2,
                                                 _rs1,
                                                 _imm));
}

/*
d_jit_sparc_emit_xori
  A format-3 word, immediate form: op 2, op3 3. -1 when _imm does not fit 13
signed bits.
*/
int
d_jit_sparc_emit_xori(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_sparc_fits_simm13(_imm))
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3i(2,
                                                 _rd,
                                                 3,
                                                 _rs1,
                                                 _imm));
}

/*
d_jit_sparc_emit_addcci
  A format-3 word, immediate form: op 2, op3 16. -1 when _imm does not fit 13
signed bits.
*/
int
d_jit_sparc_emit_addcci(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_sparc_fits_simm13(_imm))
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3i(2,
                                                 _rd,
                                                 16,
                                                 _rs1,
                                                 _imm));
}

/*
d_jit_sparc_emit_subcci
  A format-3 word, immediate form: op 2, op3 20. -1 when _imm does not fit 13
signed bits.
*/
int
d_jit_sparc_emit_subcci(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_sparc_fits_simm13(_imm))
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3i(2,
                                                 _rd,
                                                 20,
                                                 _rs1,
                                                 _imm));
}


//==============================================================================
// 3.  SHIFTS (32-BIT)
//==============================================================================

/*
d_jit_sparc_emit_sll
  A shift word: op3 37.
*/
int
d_jit_sparc_emit_sll(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_shift(37,
                                                   _rd,
                                                   _rs1,
                                                   0,
                                                   0,
                                                   (uint32_t)_rs2));
}

/*
d_jit_sparc_emit_slli
  A shift word: op3 37. -1 when _shcnt exceeds 31.
*/
int
d_jit_sparc_emit_slli(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    unsigned       _shcnt
)
{
    if (_shcnt > 31)
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_shift(37,
                                                   _rd,
                                                   _rs1,
                                                   0,
                                                   1,
                                                   _shcnt));
}

/*
d_jit_sparc_emit_srl
  A shift word: op3 38.
*/
int
d_jit_sparc_emit_srl(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_shift(38,
                                                   _rd,
                                                   _rs1,
                                                   0,
                                                   0,
                                                   (uint32_t)_rs2));
}

/*
d_jit_sparc_emit_srli
  A shift word: op3 38. -1 when _shcnt exceeds 31.
*/
int
d_jit_sparc_emit_srli(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    unsigned       _shcnt
)
{
    if (_shcnt > 31)
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_shift(38,
                                                   _rd,
                                                   _rs1,
                                                   0,
                                                   1,
                                                   _shcnt));
}

/*
d_jit_sparc_emit_sra
  A shift word: op3 39.
*/
int
d_jit_sparc_emit_sra(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_shift(39,
                                                   _rd,
                                                   _rs1,
                                                   0,
                                                   0,
                                                   (uint32_t)_rs2));
}

/*
d_jit_sparc_emit_srai
  A shift word: op3 39. -1 when _shcnt exceeds 31.
*/
int
d_jit_sparc_emit_srai(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    unsigned       _shcnt
)
{
    if (_shcnt > 31)
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_shift(39,
                                                   _rd,
                                                   _rs1,
                                                   0,
                                                   1,
                                                   _shcnt));
}


//==============================================================================
// 4.  MULTIPLY / DIVIDE (V8, VIA %y)
//==============================================================================

/*
d_jit_sparc_emit_umul
  A format-3 word, register form: op 2, op3 10.
*/
int
d_jit_sparc_emit_umul(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 10,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_smul
  A format-3 word, register form: op 2, op3 11.
*/
int
d_jit_sparc_emit_smul(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 11,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_udiv
  A format-3 word, register form: op 2, op3 14.
*/
int
d_jit_sparc_emit_udiv(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 14,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_sdiv
  A format-3 word, register form: op 2, op3 15.
*/
int
d_jit_sparc_emit_sdiv(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 15,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_rd_y
  A format-3 word, register form: op 2, op3 0x28.
*/
int
d_jit_sparc_emit_rd_y(
    dj_jit_buffer* _buf,
    int            _rd
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 0x28,
                                                 0,
                                                 0));
}

/*
d_jit_sparc_emit_wr_yi
  A format-3 word, immediate form: op 2, op3 0x30. -1 when _imm does not fit 13
signed bits.
*/
int
d_jit_sparc_emit_wr_yi(
    dj_jit_buffer* _buf,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_sparc_fits_simm13(_imm))
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3i(2,
                                                 0,
                                                 0x30,
                                                 _rs1,
                                                 _imm));
}


//==============================================================================
// 5.  SETHI / SET
//==============================================================================

/*
d_jit_sparc_emit_sethi
  A sethi word.
*/
int
d_jit_sparc_emit_sethi(
    dj_jit_buffer* _buf,
    int            _rd,
    uint32_t       _imm22
)
{
    if (_imm22 > 0x3FFFFFu)
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_sethi_w(_rd,
                                                     _imm22));
}

/*
d_jit_sparc_emit_set
  or from %g0 when the value fits 13 signed bits; otherwise sethi with the high
22 bits, then or with the low 10 unless they are 0.
*/
int
d_jit_sparc_emit_set(
    dj_jit_buffer* _buf,
    int            _rd,
    int32_t        _imm
)
{
    if (d_jit_sparc_fits_simm13(_imm))
    {
        // or %g0, imm, rd
        return d_jit_sparc_emit_word(_buf,
                                     d_jit_sparc_f3i(2,
                                                     _rd,
                                                     0x02,
                                                     0,
                                                     _imm));
    }

    {
        uint32_t u    = (uint32_t)_imm;
        uint32_t hi22 = (u >> 10) & 0x3FFFFFu;
        uint32_t lo10 = u & 0x3FFu;
        if (d_jit_sparc_emit_word(_buf,
                                  d_jit_sparc_sethi_w(_rd,
                                                      hi22)) != 0)
        {
            return -1;
        }

        if (lo10 == 0u)
        {
            return 0;
        }

        // or rd, lo10, rd
        return d_jit_sparc_emit_word(_buf,
                                     d_jit_sparc_f3i(2,
                                                     _rd,
                                                     0x02,
                                                     _rd,
                                                     (int32_t)lo10));
    }
}


//==============================================================================
// 6.  LOADS / STORES (IMMEDIATE ADDRESSING)
//==============================================================================

/*
d_jit_sparc_emit_ldub
  A format-3 word, immediate form: op 3, op3 1. -1 when _imm does not fit 13
signed bits.
*/
int
d_jit_sparc_emit_ldub(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_sparc_fits_simm13(_imm))
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3i(3,
                                                 _rd,
                                                 1,
                                                 _rs1,
                                                 _imm));
}

/*
d_jit_sparc_emit_ldsb
  A format-3 word, immediate form: op 3, op3 9. -1 when _imm does not fit 13
signed bits.
*/
int
d_jit_sparc_emit_ldsb(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_sparc_fits_simm13(_imm))
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3i(3,
                                                 _rd,
                                                 9,
                                                 _rs1,
                                                 _imm));
}

/*
d_jit_sparc_emit_lduh
  A format-3 word, immediate form: op 3, op3 2. -1 when _imm does not fit 13
signed bits.
*/
int
d_jit_sparc_emit_lduh(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_sparc_fits_simm13(_imm))
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3i(3,
                                                 _rd,
                                                 2,
                                                 _rs1,
                                                 _imm));
}

/*
d_jit_sparc_emit_ldsh
  A format-3 word, immediate form: op 3, op3 10. -1 when _imm does not fit 13
signed bits.
*/
int
d_jit_sparc_emit_ldsh(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_sparc_fits_simm13(_imm))
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3i(3,
                                                 _rd,
                                                 10,
                                                 _rs1,
                                                 _imm));
}

/*
d_jit_sparc_emit_ld
  A format-3 word, immediate form: op 3, op3 0. -1 when _imm does not fit 13
signed bits.
*/
int
d_jit_sparc_emit_ld(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_sparc_fits_simm13(_imm))
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3i(3,
                                                 _rd,
                                                 0,
                                                 _rs1,
                                                 _imm));
}

/*
d_jit_sparc_emit_stb
  A format-3 word, immediate form: op 3, op3 5. -1 when _imm does not fit 13
signed bits.
*/
int
d_jit_sparc_emit_stb(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_sparc_fits_simm13(_imm))
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3i(3,
                                                 _rd,
                                                 5,
                                                 _rs1,
                                                 _imm));
}

/*
d_jit_sparc_emit_sth
  A format-3 word, immediate form: op 3, op3 6. -1 when _imm does not fit 13
signed bits.
*/
int
d_jit_sparc_emit_sth(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_sparc_fits_simm13(_imm))
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3i(3,
                                                 _rd,
                                                 6,
                                                 _rs1,
                                                 _imm));
}

/*
d_jit_sparc_emit_st
  A format-3 word, immediate form: op 3, op3 4. -1 when _imm does not fit 13
signed bits.
*/
int
d_jit_sparc_emit_st(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_sparc_fits_simm13(_imm))
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3i(3,
                                                 _rd,
                                                 4,
                                                 _rs1,
                                                 _imm));
}


//==============================================================================
// 7.  CONTROL TRANSFER
//==============================================================================

/*
d_jit_sparc_emit_bicc
  The Bicc word (op 0, op2 2) with the condition in bits 28-25, linked to the
label by the 22-bit relocation.
*/
int
d_jit_sparc_emit_bicc(
    dj_jit_buffer* _buf,
    unsigned       _cond,
    dj_jit_label*  _target
)
{
    uint32_t w = ((_cond & 0xFu) << 25) | (2u << 22);   // op=0, op2=Bicc

    return d_jit_sparc_br(_buf,
                          w,
                          d_jit_sparc_reloc_disp22,
                          _target);
}

/*
d_jit_sparc_emit_ba
  As d_jit_sparc_emit_bicc(_buf, D_JIT_SPARC_COND_A, _target).
*/
int
d_jit_sparc_emit_ba(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_sparc_emit_bicc(_buf,
                                 D_JIT_SPARC_COND_A,
                                 _target);
}

/*
d_jit_sparc_emit_be
  As d_jit_sparc_emit_bicc(_buf, D_JIT_SPARC_COND_E, _target).
*/
int
d_jit_sparc_emit_be(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_sparc_emit_bicc(_buf,
                                 D_JIT_SPARC_COND_E,
                                 _target);
}

/*
d_jit_sparc_emit_bne
  As d_jit_sparc_emit_bicc(_buf, D_JIT_SPARC_COND_NE, _target).
*/
int
d_jit_sparc_emit_bne(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_sparc_emit_bicc(_buf,
                                 D_JIT_SPARC_COND_NE,
                                 _target);
}

/*
d_jit_sparc_emit_bl
  As d_jit_sparc_emit_bicc(_buf, D_JIT_SPARC_COND_L, _target).
*/
int
d_jit_sparc_emit_bl(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_sparc_emit_bicc(_buf,
                                 D_JIT_SPARC_COND_L,
                                 _target);
}

/*
d_jit_sparc_emit_ble
  As d_jit_sparc_emit_bicc(_buf, D_JIT_SPARC_COND_LE, _target).
*/
int
d_jit_sparc_emit_ble(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_sparc_emit_bicc(_buf,
                                 D_JIT_SPARC_COND_LE,
                                 _target);
}

/*
d_jit_sparc_emit_bg
  As d_jit_sparc_emit_bicc(_buf, D_JIT_SPARC_COND_G, _target).
*/
int
d_jit_sparc_emit_bg(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_sparc_emit_bicc(_buf,
                                 D_JIT_SPARC_COND_G,
                                 _target);
}

/*
d_jit_sparc_emit_bge
  As d_jit_sparc_emit_bicc(_buf, D_JIT_SPARC_COND_GE, _target).
*/
int
d_jit_sparc_emit_bge(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_sparc_emit_bicc(_buf,
                                 D_JIT_SPARC_COND_GE,
                                 _target);
}

/*
d_jit_sparc_emit_bgu
  As d_jit_sparc_emit_bicc(_buf, D_JIT_SPARC_COND_GU, _target).
*/
int
d_jit_sparc_emit_bgu(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_sparc_emit_bicc(_buf,
                                 D_JIT_SPARC_COND_GU,
                                 _target);
}

/*
d_jit_sparc_emit_bleu
  As d_jit_sparc_emit_bicc(_buf, D_JIT_SPARC_COND_LEU, _target).
*/
int
d_jit_sparc_emit_bleu(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_sparc_emit_bicc(_buf,
                                 D_JIT_SPARC_COND_LEU,
                                 _target);
}

/*
d_jit_sparc_emit_bgeu
  As d_jit_sparc_emit_bicc(_buf, D_JIT_SPARC_COND_GEU, _target).
*/
int
d_jit_sparc_emit_bgeu(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_sparc_emit_bicc(_buf,
                                 D_JIT_SPARC_COND_GEU,
                                 _target);
}

/*
d_jit_sparc_emit_blu
  As d_jit_sparc_emit_bicc(_buf, D_JIT_SPARC_COND_LU, _target).
*/
int
d_jit_sparc_emit_blu(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_sparc_emit_bicc(_buf,
                                 D_JIT_SPARC_COND_LU,
                                 _target);
}

/*
d_jit_sparc_emit_call
  The branch word (1u << 30), linked to the label.
*/
int
d_jit_sparc_emit_call(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_sparc_br(_buf,
                          (1u << 30),
                          d_jit_sparc_reloc_disp30,
                          _target);
}

/*
d_jit_sparc_emit_jmpl
  A format-3 word, immediate form: op 2, op3 0x38. -1 when _imm does not fit 13
signed bits.
*/
int
d_jit_sparc_emit_jmpl(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_sparc_fits_simm13(_imm))
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3i(2,
                                                 _rd,
                                                 0x38,
                                                 _rs1,
                                                 _imm));
}

/*
d_jit_sparc_emit_ret
  A format-3 word, immediate form: op 2, op3 0x38.
*/
int
d_jit_sparc_emit_ret(
    dj_jit_buffer* _buf
)
{
    // jmpl %i7 + 8, %g0

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3i(2,
                                                 0,
                                                 0x38,
                                                 31,
                                                 8));
}

/*
d_jit_sparc_emit_retl
  A format-3 word, immediate form: op 2, op3 0x38.
*/
int
d_jit_sparc_emit_retl(
    dj_jit_buffer* _buf
)
{
    // jmpl %o7 + 8, %g0

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3i(2,
                                                 0,
                                                 0x38,
                                                 15,
                                                 8));
}


//==============================================================================
// 8.  REGISTER-WINDOW AND PSEUDO-INSTRUCTIONS
//==============================================================================

/*
d_jit_sparc_emit_save_i
  A format-3 word, immediate form: op 2, op3 0x3C. -1 when _imm does not fit 13
signed bits.
*/
int
d_jit_sparc_emit_save_i(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_sparc_fits_simm13(_imm))
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3i(2,
                                                 _rd,
                                                 0x3C,
                                                 _rs1,
                                                 _imm));
}

/*
d_jit_sparc_emit_restore
  A format-3 word, register form: op 2, op3 0x3D.
*/
int
d_jit_sparc_emit_restore(
    dj_jit_buffer* _buf
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 0,
                                                 0x3D,
                                                 0,
                                                 0));
}

/*
d_jit_sparc_emit_nop
  The word 0x01000000u.
*/
int
d_jit_sparc_emit_nop(
    dj_jit_buffer* _buf
)
{
    return d_jit_sparc_emit_word(_buf,
                                 0x01000000u);   // sethi 0, %g0
}

/*
d_jit_sparc_emit_mov
  A format-3 word, register form: op 2, op3 0x02.
*/
int
d_jit_sparc_emit_mov(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs
)
{
    // or %g0, rs, rd

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 0x02,
                                                 0,
                                                 _rs));
}

/*
d_jit_sparc_emit_cmp
  A format-3 word, register form: op 2, op3 0x14.
*/
int
d_jit_sparc_emit_cmp(
    dj_jit_buffer* _buf,
    int            _rs1,
    int            _rs2
)
{
    // subcc rs1, rs2, %g0

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 0,
                                                 0x14,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_cmpi
  A format-3 word, immediate form: op 2, op3 0x14. -1 when _imm does not fit 13
signed bits.
*/
int
d_jit_sparc_emit_cmpi(
    dj_jit_buffer* _buf,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_sparc_fits_simm13(_imm))
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3i(2,
                                                 0,
                                                 0x14,
                                                 _rs1,
                                                 _imm));
}


//==============================================================================
// 50. V9-ONLY (INVALID ON A PURE V8 TARGET)
//==============================================================================

/*
d_jit_sparc_emit_ldsw
  A format-3 word, immediate form: op 3, op3 8. -1 when _imm does not fit 13
signed bits.
*/
int
d_jit_sparc_emit_ldsw(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_sparc_fits_simm13(_imm))
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3i(3,
                                                 _rd,
                                                 8,
                                                 _rs1,
                                                 _imm));
}

/*
d_jit_sparc_emit_ldx
  A format-3 word, immediate form: op 3, op3 11. -1 when _imm does not fit 13
signed bits.
*/
int
d_jit_sparc_emit_ldx(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_sparc_fits_simm13(_imm))
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3i(3,
                                                 _rd,
                                                 11,
                                                 _rs1,
                                                 _imm));
}

/*
d_jit_sparc_emit_stx
  A format-3 word, immediate form: op 3, op3 14. -1 when _imm does not fit 13
signed bits.
*/
int
d_jit_sparc_emit_stx(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int32_t        _imm
)
{
    if (!d_jit_sparc_fits_simm13(_imm))
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3i(3,
                                                 _rd,
                                                 14,
                                                 _rs1,
                                                 _imm));
}

/*
d_jit_sparc_emit_sllx
  A shift word: op3 37, 64-bit (x set).
*/
int
d_jit_sparc_emit_sllx(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_shift(37,
                                                   _rd,
                                                   _rs1,
                                                   1,
                                                   0,
                                                   (uint32_t)_rs2));
}

/*
d_jit_sparc_emit_sllxi
  A shift word: op3 37, 64-bit (x set). -1 when _shcnt exceeds 63.
*/
int
d_jit_sparc_emit_sllxi(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    unsigned       _shcnt
)
{
    if (_shcnt > 63)
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_shift(37,
                                                   _rd,
                                                   _rs1,
                                                   1,
                                                   1,
                                                   _shcnt));
}

/*
d_jit_sparc_emit_srlx
  A shift word: op3 38, 64-bit (x set).
*/
int
d_jit_sparc_emit_srlx(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_shift(38,
                                                   _rd,
                                                   _rs1,
                                                   1,
                                                   0,
                                                   (uint32_t)_rs2));
}

/*
d_jit_sparc_emit_srlxi
  A shift word: op3 38, 64-bit (x set). -1 when _shcnt exceeds 63.
*/
int
d_jit_sparc_emit_srlxi(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    unsigned       _shcnt
)
{
    if (_shcnt > 63)
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_shift(38,
                                                   _rd,
                                                   _rs1,
                                                   1,
                                                   1,
                                                   _shcnt));
}

/*
d_jit_sparc_emit_srax
  A shift word: op3 39, 64-bit (x set).
*/
int
d_jit_sparc_emit_srax(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_shift(39,
                                                   _rd,
                                                   _rs1,
                                                   1,
                                                   0,
                                                   (uint32_t)_rs2));
}

/*
d_jit_sparc_emit_sraxi
  A shift word: op3 39, 64-bit (x set). -1 when _shcnt exceeds 63.
*/
int
d_jit_sparc_emit_sraxi(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    unsigned       _shcnt
)
{
    if (_shcnt > 63)
    {
        return -1;
    }

    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_shift(39,
                                                   _rd,
                                                   _rs1,
                                                   1,
                                                   1,
                                                   _shcnt));
}

/*
d_jit_sparc_emit_mulx
  A format-3 word, register form: op 2, op3 9.
*/
int
d_jit_sparc_emit_mulx(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 9,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_udivx
  A format-3 word, register form: op 2, op3 13.
*/
int
d_jit_sparc_emit_udivx(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 13,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_sdivx
  A format-3 word, register form: op 2, op3 45.
*/
int
d_jit_sparc_emit_sdivx(
    dj_jit_buffer* _buf,
    int            _rd,
    int            _rs1,
    int            _rs2
)
{
    return d_jit_sparc_emit_word(_buf,
                                 d_jit_sparc_f3r(2,
                                                 _rd,
                                                 45,
                                                 _rs1,
                                                 _rs2));
}

/*
d_jit_sparc_emit_bpcc
  The BPcc word (op 0, op2 1) with the condition in bits 28-25, cc in bits 21-20
and the prediction bit set, linked to the label by the 19-bit relocation.
*/
int
d_jit_sparc_emit_bpcc(
    dj_jit_buffer* _buf,
    unsigned       _cond,
    int            _cc,
    dj_jit_label*  _target
)
{
    // op=0, op2=BPcc(1), cc in [21:20], predict-taken (p=1)
    uint32_t w = ((_cond & 0xFu) << 25) | (1u << 22)
               | (((uint32_t)_cc & 3u) << 20) | (1u << 19);

    return d_jit_sparc_br(_buf,
                          w,
                          d_jit_sparc_reloc_disp19,
                          _target);
}


//==============================================================================
// 9.  DIAGNOSTICS
//==============================================================================

/*
d_jit_sparc_reg_name
  The name from a table of the 32 registers, %g0 to %i7, indexed by the number;
"?" outside it.
*/
const char*
d_jit_sparc_reg_name(
    int _reg
)
{
    static const char* const names[32] = {
        "%g0", "%g1", "%g2", "%g3", "%g4", "%g5", "%g6", "%g7",
        "%o0", "%o1", "%o2", "%o3", "%o4", "%o5", "%o6", "%o7",
        "%l0", "%l1", "%l2", "%l3", "%l4", "%l5", "%l6", "%l7",
        "%i0", "%i1", "%i2", "%i3", "%i4", "%i5", "%i6", "%i7"
    };

    return ( (_reg >= 0) &&
             (_reg < 32) ) ? names[_reg] : "?";
}
