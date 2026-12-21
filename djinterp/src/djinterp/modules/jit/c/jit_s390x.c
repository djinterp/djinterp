/*******************************************************************************
* djinterp [jit]                                                     jit_s390x.c
*
* djinterp s390x (IBM z/Architecture) JIT encoder - implementation.
*   Instructions are variable length (2/4/6 bytes) and big-endian, so each form
* encoder fills a byte array most-significant-byte first and appends it whole.
* The eight helpers cover the formats used here: RR, RRE, RI, RIL, RX, RXY, RS,
* and RSY. The RXY/RSY 20-bit displacement is split into a 12-bit low part and
* an 8-bit high part. The relocations patch a branch's halfword displacement
* - ri16 for the RI relative branches, ril32 for the RIL ones - a signed
* count of halfwords from the branch, with a big-endian read-modify-write.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/jit/c/jit_s390x.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.16
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../../inc/djinterp/modules/jit/c/jit_s390x.h"  // corresponding header


//==============================================================================
// 1.  BIG-ENDIAN VARIABLE-LENGTH EMIT + RELOCATIONS + FORM ENCODERS
//==============================================================================

/**
 * @brief Emits an RR-format instruction.
 *
 * @param[in,out] _buf  the buffer.
 * @param[in]     _op8  the opcode byte.
 * @param[in]     _r1   the r1 register.
 * @param[in]     _r2   the r2 register.
 * @return 0 on success, or -1 when it cannot be appended.
 */
static
int
d_jit_s390x_rr(
    dj_jit_buffer* _buf,
    unsigned       _op8,
    int            _r1,
    int            _r2
)
{
    const unsigned char b[2] =
    {
        (unsigned char)_op8,
        (unsigned char)(((_r1 & 0xF) << 4) | (_r2 & 0xF))
    };

    return d_jit_emit(_buf,
                      b,
                      2);
}

/**
 * @brief Emits an RRE-format instruction.
 *
 * @param[in,out] _buf   the buffer.
 * @param[in]     _op16  the 16-bit opcode.
 * @param[in]     _r1    the r1 register.
 * @param[in]     _r2    the r2 register.
 * @return 0 on success, or -1 when it cannot be appended.
 */
static
int
d_jit_s390x_rre(
    dj_jit_buffer* _buf,
    unsigned       _op16,
    int            _r1,
    int            _r2
)
{
    const unsigned char b[4] =
    {
        (unsigned char)(_op16 >> 8),
        (unsigned char)(_op16 & 0xFF),
        0x00,
        (unsigned char)(((_r1 & 0xF) << 4) | (_r2 & 0xF))
    };

    return d_jit_emit(_buf,
                      b,
                      4);
}

/**
 * @brief Emits an RI-format instruction.
 *
 * @param[in,out] _buf  the buffer.
 * @param[in]     _op8  the opcode byte.
 * @param[in]     _r1   the r1 register.
 * @param[in]     _op4  the 4-bit opcode extension.
 * @param[in]     _imm  the 16-bit immediate.
 * @return 0 on success, or -1 when it cannot be appended.
 */
static
int
d_jit_s390x_ri(
    dj_jit_buffer* _buf,
    unsigned       _op8,
    int            _r1,
    unsigned       _op4,
    uint16_t       _imm
)
{
    const unsigned char b[4] =
    {
        (unsigned char)_op8,
        (unsigned char)(((_r1 & 0xF) << 4) | (_op4 & 0xF)),
        (unsigned char)((_imm >> 8) & 0xFF),
        (unsigned char)(_imm & 0xFF)
    };

    return d_jit_emit(_buf,
                      b,
                      4);
}

/**
 * @brief Emits an RIL-format instruction.
 *
 * @param[in,out] _buf  the buffer.
 * @param[in]     _op8  the opcode byte.
 * @param[in]     _r1   the r1 register.
 * @param[in]     _op4  the 4-bit opcode extension.
 * @param[in]     _imm  the 32-bit immediate.
 * @return 0 on success, or -1 when it cannot be appended.
 */
static
int
d_jit_s390x_ril(
    dj_jit_buffer* _buf,
    unsigned       _op8,
    int            _r1,
    unsigned       _op4,
    uint32_t       _imm
)
{
    const unsigned char b[6] =
    {
        (unsigned char)_op8,
        (unsigned char)(((_r1 & 0xF) << 4) | (_op4 & 0xF)),
        (unsigned char)((_imm >> 24) & 0xFF),
        (unsigned char)((_imm >> 16) & 0xFF),
        (unsigned char)((_imm >> 8) & 0xFF),
        (unsigned char)(_imm & 0xFF)
    };

    return d_jit_emit(_buf,
                      b,
                      6);
}

/**
 * @brief Emits an RX-format instruction.
 *
 * @param[in,out] _buf  the buffer.
 * @param[in]     _op8  the opcode byte.
 * @param[in]     _r1   the r1 register.
 * @param[in]     _d    the 12-bit displacement.
 * @param[in]     _x    the index register, 0 for none.
 * @param[in]     _b    the base register, 0 for none.
 * @return 0 on success, or -1 when it cannot be appended.
 */
static
int
d_jit_s390x_rx(
    dj_jit_buffer* _buf,
    unsigned       _op8,
    int            _r1,
    uint32_t       _d,
    int            _x,
    int            _b
)
{
    const unsigned char by[4] =
    {
        (unsigned char)_op8,
        (unsigned char)(((_r1 & 0xF) << 4) | (_x & 0xF)),
        (unsigned char)(((_b & 0xF) << 4) | ((_d >> 8) & 0xF)),
        (unsigned char)(_d & 0xFF)
    };

    return d_jit_emit(_buf,
                      by,
                      4);
}

/**
 * @brief Emits an RXY-format instruction.
 *
 * @param[in,out] _buf  the buffer.
 * @param[in]     _op8  the first opcode byte.
 * @param[in]     _r1   the r1 register.
 * @param[in]     _d    the signed 20-bit displacement.
 * @param[in]     _x    the index register, 0 for none.
 * @param[in]     _b    the base register, 0 for none.
 * @param[in]     _op2  the last opcode byte.
 * @return 0 on success, or -1 when it cannot be appended.
 *
 * The displacement goes in two fields, its low 12 bits, then its high 8.
 */
static
int
d_jit_s390x_rxy(
    dj_jit_buffer* _buf,
    unsigned       _op8,
    int            _r1,
    int32_t        _d,
    int            _x,
    int            _b,
    unsigned       _op2
)
{
    const uint32_t d20 = (uint32_t)_d & 0xFFFFFu;
    const uint32_t dl  = d20 & 0xFFFu;
    const uint32_t dh  = (d20 >> 12) & 0xFFu;

    const unsigned char by[6] =
    {
        (unsigned char)_op8,
        (unsigned char)(((_r1 & 0xF) << 4) | (_x & 0xF)),
        (unsigned char)(((_b & 0xF) << 4) | ((dl >> 8) & 0xF)),
        (unsigned char)(dl & 0xFF),
        (unsigned char)dh,
        (unsigned char)_op2
    };

    return d_jit_emit(_buf,
                      by,
                      6);
}

/**
 * @brief Emits an RS-format instruction.
 *
 * @param[in,out] _buf  the buffer.
 * @param[in]     _op8  the opcode byte.
 * @param[in]     _r1   the r1 register.
 * @param[in]     _r3   the r3 register.
 * @param[in]     _d    the 12-bit displacement.
 * @param[in]     _b    the base register, 0 for none.
 * @return 0 on success, or -1 when it cannot be appended.
 */
static
int
d_jit_s390x_rs(
    dj_jit_buffer* _buf,
    unsigned       _op8,
    int            _r1,
    int            _r3,
    uint32_t       _d,
    int            _b
)
{
    const unsigned char b[4] =
    {
        (unsigned char)_op8,
        (unsigned char)(((_r1 & 0xF) << 4) | (_r3 & 0xF)),
        (unsigned char)(((_b & 0xF) << 4) | ((_d >> 8) & 0xF)),
        (unsigned char)(_d & 0xFF)
    };

    return d_jit_emit(_buf,
                      b,
                      4);
}

/**
 * @brief Emits an RSY-format instruction.
 *
 * @param[in,out] _buf  the buffer.
 * @param[in]     _op8  the first opcode byte.
 * @param[in]     _r1   the r1 register.
 * @param[in]     _r3   the r3 register.
 * @param[in]     _d    the signed 20-bit displacement.
 * @param[in]     _b    the base register, 0 for none.
 * @param[in]     _op2  the last opcode byte.
 * @return 0 on success, or -1 when it cannot be appended.
 *
 * The displacement goes in two fields, as RXY has it.
 */
static
int
d_jit_s390x_rsy(
    dj_jit_buffer* _buf,
    unsigned       _op8,
    int            _r1,
    int            _r3,
    int32_t        _d,
    int            _b,
    unsigned       _op2
)
{
    const uint32_t d20 = (uint32_t)_d & 0xFFFFFu;
    const uint32_t dl  = d20 & 0xFFFu;
    const uint32_t dh  = (d20 >> 12) & 0xFFu;

    const unsigned char by[6] =
    {
        (unsigned char)_op8,
        (unsigned char)(((_r1 & 0xF) << 4) | (_r3 & 0xF)),
        (unsigned char)(((_b & 0xF) << 4) | ((dl >> 8) & 0xF)),
        (unsigned char)(dl & 0xFF),
        (unsigned char)dh,
        (unsigned char)_op2
    };

    return d_jit_emit(_buf,
                      by,
                      6);
}

/**
 * @brief Patches an RI-format relative branch's 16-bit immediate so it reaches
 *        the target.
 *
 * @param[in,out] _buf     the buffer that holds the branch.
 * @param[in]     _at      the branch's offset in the buffer.
 * @param[in]     _target  the target's offset in the buffer.
 * @return 0 on success, or -1 when the displacement is misaligned or out of
 *         range, or the branch is not in the buffer.
 *
 * A signed count of halfwords from the branch, written big-endian.
 */
static
int
d_jit_s390x_reloc_ri16(
    dj_jit_buffer* _buf,
    size_t         _at,
    size_t         _target
)
{
    long long off = (long long)_target - (long long)_at;
    long long h = 0;
    if (off & 1)
    {
        return -1;
    }

    h = off / 2;
    if ( (h < -32768) ||
         (h > 32767) )
    {
        return -1;
    }

    if (_at + 4 > _buf->size)
    {
        return -1;
    }

    _buf->code[_at + 2] = (unsigned char)((h >> 8) & 0xFF);
    _buf->code[_at + 3] = (unsigned char)(h & 0xFF);

    return 0;
}

/**
 * @brief Patches an RIL-format relative instruction's 32-bit immediate so it
 *        reaches the target.
 *
 * @param[in,out] _buf     the buffer that holds the branch.
 * @param[in]     _at      the branch's offset in the buffer.
 * @param[in]     _target  the target's offset in the buffer.
 * @return 0 on success, or -1 when the displacement is misaligned or out of
 *         range, or the branch is not in the buffer.
 *
 * A signed count of halfwords from the instruction, written big-endian.
 */
static
int
d_jit_s390x_reloc_ril32(
    dj_jit_buffer* _buf,
    size_t         _at,
    size_t         _target
)
{
    long long off = (long long)_target - (long long)_at;
    long long h = 0;
    if (off & 1)
    {
        return -1;
    }

    h = off / 2;
    if ( (h < -2147483647LL - 1) ||
         (h > 2147483647LL) )
    {
        return -1;
    }

    if (_at + 6 > _buf->size)
    {
        return -1;
    }

    _buf->code[_at + 2] = (unsigned char)((h >> 24) & 0xFF);
    _buf->code[_at + 3] = (unsigned char)((h >> 16) & 0xFF);
    _buf->code[_at + 4] = (unsigned char)((h >> 8) & 0xFF);
    _buf->code[_at + 5] = (unsigned char)(h & 0xFF);

    return 0;
}

/**
 * @brief Emits an RI-format relative branch, then records the label's reference
 *        to it.
 *
 * @param[in,out] _buf    the buffer.
 * @param[in]     _op8    the opcode byte.
 * @param[in]     _field  the R1 or M1 field.
 * @param[in]     _op4    the 4-bit opcode extension.
 * @param[in,out] _t      the label.
 * @return 0 on success, or -1 when the word cannot be appended or linked to its
 *         label.
 */
static
int
d_jit_s390x_bri(
    dj_jit_buffer* _buf,
    unsigned       _op8,
    int            _field,
    unsigned       _op4,
    dj_jit_label*  _t
)
{
    const size_t at = _buf->size;

    const unsigned char b[4] =
    {
        (unsigned char)_op8,
        (unsigned char)(((_field & 0xF) << 4) | (_op4 & 0xF)),
        0,
        0
    };

    if (d_jit_emit(_buf,
                   b,
                   4) != 0)
    {
        return -1;
    }

    return d_jit_label_reference(_buf,
                                 _t,
                                 at,
                                 d_jit_s390x_reloc_ri16);
}

/**
 * @brief Emits an RIL-format relative branch, then records the label's
 *        reference to it.
 *
 * @param[in,out] _buf    the buffer.
 * @param[in]     _op8    the opcode byte.
 * @param[in]     _field  the R1 or M1 field.
 * @param[in]     _op4    the 4-bit opcode extension.
 * @param[in,out] _t      the label.
 * @return 0 on success, or -1 when the word cannot be appended or linked to its
 *         label.
 */
static
int
d_jit_s390x_bril(
    dj_jit_buffer* _buf,
    unsigned       _op8,
    int            _field,
    unsigned       _op4,
    dj_jit_label*  _t
)
{
    const size_t at = _buf->size;

    const unsigned char b[6] =
    {
        (unsigned char)_op8,
        (unsigned char)(((_field & 0xF) << 4) | (_op4 & 0xF)),
        0,
        0,
        0,
        0
    };

    if (d_jit_emit(_buf,
                   b,
                   6) != 0)
    {
        return -1;
    }

    return d_jit_label_reference(_buf,
                                 _t,
                                 at,
                                 d_jit_s390x_reloc_ril32);
}

/**
 * @brief Says whether a value fits 16 signed bits.
 *
 * @param[in] _v  the value.
 * @return 1 when it fits, 0 when it does not.
 */
static
int
d_jit_s390x_fits_s16(
    int32_t _v
)
{
    return ( (_v >= -32768) &&
             (_v <= 32767) );
}


//==============================================================================
// 2.  REGISTER MOVES / LOAD-AND-TEST / EXTEND
//==============================================================================

/*
d_jit_s390x_emit_lr
  An RR-format instruction: opcode 0x18.
*/
int
d_jit_s390x_emit_lr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rr(_buf,
                          0x18,
                          _r1,
                          _r2);
}

/*
d_jit_s390x_emit_ltr
  An RR-format instruction: opcode 0x12.
*/
int
d_jit_s390x_emit_ltr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rr(_buf,
                          0x12,
                          _r1,
                          _r2);
}

/*
d_jit_s390x_emit_lcr
  An RR-format instruction: opcode 0x13.
*/
int
d_jit_s390x_emit_lcr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rr(_buf,
                          0x13,
                          _r1,
                          _r2);
}

/*
d_jit_s390x_emit_lgr
  An RRE-format instruction: opcode 0xB904.
*/
int
d_jit_s390x_emit_lgr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rre(_buf,
                           0xB904,
                           _r1,
                           _r2);
}

/*
d_jit_s390x_emit_lgfr
  An RRE-format instruction: opcode 0xB914.
*/
int
d_jit_s390x_emit_lgfr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rre(_buf,
                           0xB914,
                           _r1,
                           _r2);
}

/*
d_jit_s390x_emit_llgfr
  An RRE-format instruction: opcode 0xB916.
*/
int
d_jit_s390x_emit_llgfr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rre(_buf,
                           0xB916,
                           _r1,
                           _r2);
}

/*
d_jit_s390x_emit_ltgr
  An RRE-format instruction: opcode 0xB902.
*/
int
d_jit_s390x_emit_ltgr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rre(_buf,
                           0xB902,
                           _r1,
                           _r2);
}

/*
d_jit_s390x_emit_lcgr
  An RRE-format instruction: opcode 0xB903.
*/
int
d_jit_s390x_emit_lcgr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rre(_buf,
                           0xB903,
                           _r1,
                           _r2);
}


//==============================================================================
// 3.  LOAD IMMEDIATE / ADDRESS
//==============================================================================

/*
d_jit_s390x_emit_lhi
  An RI-format instruction: opcode 0xA7/0x8. -1 when _imm does not fit 16 signed
bits.
*/
int
d_jit_s390x_emit_lhi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
)
{
    if (!d_jit_s390x_fits_s16(_imm))
    {
        return -1;
    }

    return d_jit_s390x_ri(_buf,
                          0xA7,
                          _r1,
                          0x8,
                          (uint16_t)_imm);
}

/*
d_jit_s390x_emit_lghi
  An RI-format instruction: opcode 0xA7/0x9. -1 when _imm does not fit 16 signed
bits.
*/
int
d_jit_s390x_emit_lghi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
)
{
    if (!d_jit_s390x_fits_s16(_imm))
    {
        return -1;
    }

    return d_jit_s390x_ri(_buf,
                          0xA7,
                          _r1,
                          0x9,
                          (uint16_t)_imm);
}

/*
d_jit_s390x_emit_lgfi
  An RIL-format instruction: opcode 0xC0/0x1.
*/
int
d_jit_s390x_emit_lgfi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
)
{
    return d_jit_s390x_ril(_buf,
                           0xC0,
                           _r1,
                           0x1,
                           (uint32_t)_imm);
}

/*
d_jit_s390x_emit_load_imm
  lghi when the value fits 16 signed bits, lgfi when it fits 32, otherwise iihf
with the high word, then iilf with the low.
*/
int
d_jit_s390x_emit_load_imm(
    dj_jit_buffer* _buf,
    int            _r1,
    int64_t        _imm
)
{
    if ( (_imm >= -32768) &&
         (_imm <= 32767) )
    {
        return d_jit_s390x_emit_lghi(_buf,
                                     _r1,
                                     (int32_t)_imm);
    }

    if ( (_imm >= -2147483647LL - 1) &&
         (_imm <= 2147483647LL) )
    {
        return d_jit_s390x_emit_lgfi(_buf,
                                     _r1,
                                     (int32_t)_imm);
    }

    if (d_jit_s390x_emit_iihf(_buf,
                              _r1,
                              (uint32_t)((uint64_t)_imm >> 32)) != 0)
    {
        return -1;
    }

    return d_jit_s390x_emit_iilf(_buf,
                                 _r1,
                                 (uint32_t)((uint64_t)_imm & 0xFFFFFFFFu));
}

/*
d_jit_s390x_emit_larl
  An RIL-format relative branch: opcode 0xC0/0x0, linked to the label.
*/
int
d_jit_s390x_emit_larl(
    dj_jit_buffer* _buf,
    int            _r1,
    dj_jit_label*  _target
)
{
    return d_jit_s390x_bril(_buf,
                            0xC0,
                            _r1,
                            0x0,
                            _target);
}


//==============================================================================
// 4.  ARITHMETIC (r1 = r1 op r2; immediate forms)
//==============================================================================

/*
d_jit_s390x_emit_ar
  An RR-format instruction: opcode 0x1A.
*/
int
d_jit_s390x_emit_ar(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rr(_buf,
                          0x1A,
                          _r1,
                          _r2);
}

/*
d_jit_s390x_emit_sr
  An RR-format instruction: opcode 0x1B.
*/
int
d_jit_s390x_emit_sr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rr(_buf,
                          0x1B,
                          _r1,
                          _r2);
}

/*
d_jit_s390x_emit_agr
  An RRE-format instruction: opcode 0xB908.
*/
int
d_jit_s390x_emit_agr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rre(_buf,
                           0xB908,
                           _r1,
                           _r2);
}

/*
d_jit_s390x_emit_sgr
  An RRE-format instruction: opcode 0xB909.
*/
int
d_jit_s390x_emit_sgr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rre(_buf,
                           0xB909,
                           _r1,
                           _r2);
}

/*
d_jit_s390x_emit_msr
  An RRE-format instruction: opcode 0xB252.
*/
int
d_jit_s390x_emit_msr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rre(_buf,
                           0xB252,
                           _r1,
                           _r2);
}

/*
d_jit_s390x_emit_msgr
  An RRE-format instruction: opcode 0xB90C.
*/
int
d_jit_s390x_emit_msgr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rre(_buf,
                           0xB90C,
                           _r1,
                           _r2);
}

/*
d_jit_s390x_emit_msgfr
  An RRE-format instruction: opcode 0xB91C.
*/
int
d_jit_s390x_emit_msgfr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rre(_buf,
                           0xB91C,
                           _r1,
                           _r2);
}

/*
d_jit_s390x_emit_ahi
  An RI-format instruction: opcode 0xA7/0xA. -1 when _imm does not fit 16 signed
bits.
*/
int
d_jit_s390x_emit_ahi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
)
{
    if (!d_jit_s390x_fits_s16(_imm))
    {
        return -1;
    }

    return d_jit_s390x_ri(_buf,
                          0xA7,
                          _r1,
                          0xA,
                          (uint16_t)_imm);
}

/*
d_jit_s390x_emit_aghi
  An RI-format instruction: opcode 0xA7/0xB. -1 when _imm does not fit 16 signed
bits.
*/
int
d_jit_s390x_emit_aghi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
)
{
    if (!d_jit_s390x_fits_s16(_imm))
    {
        return -1;
    }

    return d_jit_s390x_ri(_buf,
                          0xA7,
                          _r1,
                          0xB,
                          (uint16_t)_imm);
}

/*
d_jit_s390x_emit_mhi
  An RI-format instruction: opcode 0xA7/0xC. -1 when _imm does not fit 16 signed
bits.
*/
int
d_jit_s390x_emit_mhi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
)
{
    if (!d_jit_s390x_fits_s16(_imm))
    {
        return -1;
    }

    return d_jit_s390x_ri(_buf,
                          0xA7,
                          _r1,
                          0xC,
                          (uint16_t)_imm);
}

/*
d_jit_s390x_emit_mghi
  An RI-format instruction: opcode 0xA7/0xD. -1 when _imm does not fit 16 signed
bits.
*/
int
d_jit_s390x_emit_mghi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
)
{
    if (!d_jit_s390x_fits_s16(_imm))
    {
        return -1;
    }

    return d_jit_s390x_ri(_buf,
                          0xA7,
                          _r1,
                          0xD,
                          (uint16_t)_imm);
}

/*
d_jit_s390x_emit_afi
  An RIL-format instruction: opcode 0xC2/0x9.
*/
int
d_jit_s390x_emit_afi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
)
{
    return d_jit_s390x_ril(_buf,
                           0xC2,
                           _r1,
                           0x9,
                           (uint32_t)_imm);
}

/*
d_jit_s390x_emit_agfi
  An RIL-format instruction: opcode 0xC2/0x8.
*/
int
d_jit_s390x_emit_agfi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
)
{
    return d_jit_s390x_ril(_buf,
                           0xC2,
                           _r1,
                           0x8,
                           (uint32_t)_imm);
}


//==============================================================================
// 5.  DIVIDE (r1:r1+1 even/odd pair)
//==============================================================================

/*
d_jit_s390x_emit_dsgr
  An RRE-format instruction: opcode 0xB90D.
*/
int
d_jit_s390x_emit_dsgr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rre(_buf,
                           0xB90D,
                           _r1,
                           _r2);
}

/*
d_jit_s390x_emit_dsgfr
  An RRE-format instruction: opcode 0xB91D.
*/
int
d_jit_s390x_emit_dsgfr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rre(_buf,
                           0xB91D,
                           _r1,
                           _r2);
}

/*
d_jit_s390x_emit_dlgr
  An RRE-format instruction: opcode 0xB987.
*/
int
d_jit_s390x_emit_dlgr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rre(_buf,
                           0xB987,
                           _r1,
                           _r2);
}


//==============================================================================
// 6.  LOGICAL (r1 = r1 op r2; immediate forms act on 32-bit halves)
//==============================================================================

/*
d_jit_s390x_emit_nr
  An RR-format instruction: opcode 0x14.
*/
int
d_jit_s390x_emit_nr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rr(_buf,
                          0x14,
                          _r1,
                          _r2);
}

/*
d_jit_s390x_emit_or
  An RR-format instruction: opcode 0x16.
*/
int
d_jit_s390x_emit_or(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rr(_buf,
                          0x16,
                          _r1,
                          _r2);
}

/*
d_jit_s390x_emit_xr
  An RR-format instruction: opcode 0x17.
*/
int
d_jit_s390x_emit_xr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rr(_buf,
                          0x17,
                          _r1,
                          _r2);
}

/*
d_jit_s390x_emit_ngr
  An RRE-format instruction: opcode 0xB980.
*/
int
d_jit_s390x_emit_ngr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rre(_buf,
                           0xB980,
                           _r1,
                           _r2);
}

/*
d_jit_s390x_emit_ogr
  An RRE-format instruction: opcode 0xB981.
*/
int
d_jit_s390x_emit_ogr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rre(_buf,
                           0xB981,
                           _r1,
                           _r2);
}

/*
d_jit_s390x_emit_xgr
  An RRE-format instruction: opcode 0xB982.
*/
int
d_jit_s390x_emit_xgr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rre(_buf,
                           0xB982,
                           _r1,
                           _r2);
}

/*
d_jit_s390x_emit_nilf
  An RIL-format instruction: opcode 0xC0/0xB.
*/
int
d_jit_s390x_emit_nilf(
    dj_jit_buffer* _buf,
    int            _r1,
    uint32_t       _imm
)
{
    return d_jit_s390x_ril(_buf,
                           0xC0,
                           _r1,
                           0xB,
                           _imm);
}

/*
d_jit_s390x_emit_oilf
  An RIL-format instruction: opcode 0xC0/0xD.
*/
int
d_jit_s390x_emit_oilf(
    dj_jit_buffer* _buf,
    int            _r1,
    uint32_t       _imm
)
{
    return d_jit_s390x_ril(_buf,
                           0xC0,
                           _r1,
                           0xD,
                           _imm);
}

/*
d_jit_s390x_emit_xilf
  An RIL-format instruction: opcode 0xC0/0x7.
*/
int
d_jit_s390x_emit_xilf(
    dj_jit_buffer* _buf,
    int            _r1,
    uint32_t       _imm
)
{
    return d_jit_s390x_ril(_buf,
                           0xC0,
                           _r1,
                           0x7,
                           _imm);
}

/*
d_jit_s390x_emit_iihf
  An RIL-format instruction: opcode 0xC0/0x8.
*/
int
d_jit_s390x_emit_iihf(
    dj_jit_buffer* _buf,
    int            _r1,
    uint32_t       _imm
)
{
    return d_jit_s390x_ril(_buf,
                           0xC0,
                           _r1,
                           0x8,
                           _imm);
}

/*
d_jit_s390x_emit_iilf
  An RIL-format instruction: opcode 0xC0/0x9.
*/
int
d_jit_s390x_emit_iilf(
    dj_jit_buffer* _buf,
    int            _r1,
    uint32_t       _imm
)
{
    return d_jit_s390x_ril(_buf,
                           0xC0,
                           _r1,
                           0x9,
                           _imm);
}


//==============================================================================
// 7.  SHIFTS
//==============================================================================

/*
d_jit_s390x_emit_sll
  An RS-format instruction: opcode 0x89. -1 when _count exceeds 63.
*/
int
d_jit_s390x_emit_sll(
    dj_jit_buffer* _buf,
    int            _r1,
    unsigned       _count
)
{
    if (_count > 63)
    {
        return -1;
    }

    return d_jit_s390x_rs(_buf,
                          0x89,
                          _r1,
                          0,
                          _count,
                          0);
}

/*
d_jit_s390x_emit_srl
  An RS-format instruction: opcode 0x88. -1 when _count exceeds 63.
*/
int
d_jit_s390x_emit_srl(
    dj_jit_buffer* _buf,
    int            _r1,
    unsigned       _count
)
{
    if (_count > 63)
    {
        return -1;
    }

    return d_jit_s390x_rs(_buf,
                          0x88,
                          _r1,
                          0,
                          _count,
                          0);
}

/*
d_jit_s390x_emit_sra
  An RS-format instruction: opcode 0x8A. -1 when _count exceeds 63.
*/
int
d_jit_s390x_emit_sra(
    dj_jit_buffer* _buf,
    int            _r1,
    unsigned       _count
)
{
    if (_count > 63)
    {
        return -1;
    }

    return d_jit_s390x_rs(_buf,
                          0x8A,
                          _r1,
                          0,
                          _count,
                          0);
}

/*
d_jit_s390x_emit_sllg
  An RSY-format instruction: opcode 0xEB/0x0D. -1 when _count exceeds 63.
*/
int
d_jit_s390x_emit_sllg(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r3,
    unsigned       _count
)
{
    if (_count > 63)
    {
        return -1;
    }

    return d_jit_s390x_rsy(_buf,
                           0xEB,
                           _r1,
                           _r3,
                           _count,
                           0,
                           0x0D);
}

/*
d_jit_s390x_emit_srlg
  An RSY-format instruction: opcode 0xEB/0x0C. -1 when _count exceeds 63.
*/
int
d_jit_s390x_emit_srlg(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r3,
    unsigned       _count
)
{
    if (_count > 63)
    {
        return -1;
    }

    return d_jit_s390x_rsy(_buf,
                           0xEB,
                           _r1,
                           _r3,
                           _count,
                           0,
                           0x0C);
}

/*
d_jit_s390x_emit_srag
  An RSY-format instruction: opcode 0xEB/0x0A. -1 when _count exceeds 63.
*/
int
d_jit_s390x_emit_srag(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r3,
    unsigned       _count
)
{
    if (_count > 63)
    {
        return -1;
    }

    return d_jit_s390x_rsy(_buf,
                           0xEB,
                           _r1,
                           _r3,
                           _count,
                           0,
                           0x0A);
}


//==============================================================================
// 8.  COMPARE
//==============================================================================

/*
d_jit_s390x_emit_cr
  An RR-format instruction: opcode 0x19.
*/
int
d_jit_s390x_emit_cr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rr(_buf,
                          0x19,
                          _r1,
                          _r2);
}

/*
d_jit_s390x_emit_clr
  An RR-format instruction: opcode 0x15.
*/
int
d_jit_s390x_emit_clr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rr(_buf,
                          0x15,
                          _r1,
                          _r2);
}

/*
d_jit_s390x_emit_cgr
  An RRE-format instruction: opcode 0xB920.
*/
int
d_jit_s390x_emit_cgr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rre(_buf,
                           0xB920,
                           _r1,
                           _r2);
}

/*
d_jit_s390x_emit_clgr
  An RRE-format instruction: opcode 0xB921.
*/
int
d_jit_s390x_emit_clgr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rre(_buf,
                           0xB921,
                           _r1,
                           _r2);
}

/*
d_jit_s390x_emit_chi
  An RI-format instruction: opcode 0xA7/0xE. -1 when _imm does not fit 16 signed
bits.
*/
int
d_jit_s390x_emit_chi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
)
{
    if (!d_jit_s390x_fits_s16(_imm))
    {
        return -1;
    }

    return d_jit_s390x_ri(_buf,
                          0xA7,
                          _r1,
                          0xE,
                          (uint16_t)_imm);
}

/*
d_jit_s390x_emit_cghi
  An RI-format instruction: opcode 0xA7/0xF. -1 when _imm does not fit 16 signed
bits.
*/
int
d_jit_s390x_emit_cghi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
)
{
    if (!d_jit_s390x_fits_s16(_imm))
    {
        return -1;
    }

    return d_jit_s390x_ri(_buf,
                          0xA7,
                          _r1,
                          0xF,
                          (uint16_t)_imm);
}

/*
d_jit_s390x_emit_cfi
  An RIL-format instruction: opcode 0xC2/0xD.
*/
int
d_jit_s390x_emit_cfi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
)
{
    return d_jit_s390x_ril(_buf,
                           0xC2,
                           _r1,
                           0xD,
                           (uint32_t)_imm);
}

/*
d_jit_s390x_emit_cgfi
  An RIL-format instruction: opcode 0xC2/0xC.
*/
int
d_jit_s390x_emit_cgfi(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _imm
)
{
    return d_jit_s390x_ril(_buf,
                           0xC2,
                           _r1,
                           0xC,
                           (uint32_t)_imm);
}


//==============================================================================
// 9.  STORAGE - RX (12-bit unsigned displacement)
//==============================================================================

/*
d_jit_s390x_emit_l
  An RX-format instruction: opcode 0x58. -1 when _disp is negative or _disp
exceeds 4095.
*/
int
d_jit_s390x_emit_l(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
)
{
    if ( (_disp < 0) ||
         (_disp > 4095) )
    {
        return -1;
    }

    return d_jit_s390x_rx(_buf,
                          0x58,
                          _r1,
                          (uint32_t)_disp,
                          _index,
                          _base);
}

/*
d_jit_s390x_emit_st
  An RX-format instruction: opcode 0x50. -1 when _disp is negative or _disp
exceeds 4095.
*/
int
d_jit_s390x_emit_st(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
)
{
    if ( (_disp < 0) ||
         (_disp > 4095) )
    {
        return -1;
    }

    return d_jit_s390x_rx(_buf,
                          0x50,
                          _r1,
                          (uint32_t)_disp,
                          _index,
                          _base);
}

/*
d_jit_s390x_emit_a
  An RX-format instruction: opcode 0x5A. -1 when _disp is negative or _disp
exceeds 4095.
*/
int
d_jit_s390x_emit_a(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
)
{
    if ( (_disp < 0) ||
         (_disp > 4095) )
    {
        return -1;
    }

    return d_jit_s390x_rx(_buf,
                          0x5A,
                          _r1,
                          (uint32_t)_disp,
                          _index,
                          _base);
}

/*
d_jit_s390x_emit_s
  An RX-format instruction: opcode 0x5B. -1 when _disp is negative or _disp
exceeds 4095.
*/
int
d_jit_s390x_emit_s(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
)
{
    if ( (_disp < 0) ||
         (_disp > 4095) )
    {
        return -1;
    }

    return d_jit_s390x_rx(_buf,
                          0x5B,
                          _r1,
                          (uint32_t)_disp,
                          _index,
                          _base);
}

/*
d_jit_s390x_emit_c
  An RX-format instruction: opcode 0x59. -1 when _disp is negative or _disp
exceeds 4095.
*/
int
d_jit_s390x_emit_c(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
)
{
    if ( (_disp < 0) ||
         (_disp > 4095) )
    {
        return -1;
    }

    return d_jit_s390x_rx(_buf,
                          0x59,
                          _r1,
                          (uint32_t)_disp,
                          _index,
                          _base);
}

/*
d_jit_s390x_emit_la
  An RX-format instruction: opcode 0x41. -1 when _disp is negative or _disp
exceeds 4095.
*/
int
d_jit_s390x_emit_la(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
)
{
    if ( (_disp < 0) ||
         (_disp > 4095) )
    {
        return -1;
    }

    return d_jit_s390x_rx(_buf,
                          0x41,
                          _r1,
                          (uint32_t)_disp,
                          _index,
                          _base);
}


//==============================================================================
// 10. STORAGE - RXY (20-bit signed displacement)
//==============================================================================

/*
d_jit_s390x_emit_lg
  An RXY-format instruction: opcode 0xE3/0x04. -1 when _disp is below -524288 or
_disp exceeds 524287.
*/
int
d_jit_s390x_emit_lg(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
)
{
    if ( (_disp < -524288) ||
         (_disp > 524287) )
    {
        return -1;
    }

    return d_jit_s390x_rxy(_buf,
                           0xE3,
                           _r1,
                           _disp,
                           _index,
                           _base,
                           0x04);
}

/*
d_jit_s390x_emit_stg
  An RXY-format instruction: opcode 0xE3/0x24. -1 when _disp is below -524288 or
_disp exceeds 524287.
*/
int
d_jit_s390x_emit_stg(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
)
{
    if ( (_disp < -524288) ||
         (_disp > 524287) )
    {
        return -1;
    }

    return d_jit_s390x_rxy(_buf,
                           0xE3,
                           _r1,
                           _disp,
                           _index,
                           _base,
                           0x24);
}

/*
d_jit_s390x_emit_ag
  An RXY-format instruction: opcode 0xE3/0x08. -1 when _disp is below -524288 or
_disp exceeds 524287.
*/
int
d_jit_s390x_emit_ag(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
)
{
    if ( (_disp < -524288) ||
         (_disp > 524287) )
    {
        return -1;
    }

    return d_jit_s390x_rxy(_buf,
                           0xE3,
                           _r1,
                           _disp,
                           _index,
                           _base,
                           0x08);
}

/*
d_jit_s390x_emit_sg
  An RXY-format instruction: opcode 0xE3/0x09. -1 when _disp is below -524288 or
_disp exceeds 524287.
*/
int
d_jit_s390x_emit_sg(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
)
{
    if ( (_disp < -524288) ||
         (_disp > 524287) )
    {
        return -1;
    }

    return d_jit_s390x_rxy(_buf,
                           0xE3,
                           _r1,
                           _disp,
                           _index,
                           _base,
                           0x09);
}

/*
d_jit_s390x_emit_cg
  An RXY-format instruction: opcode 0xE3/0x20. -1 when _disp is below -524288 or
_disp exceeds 524287.
*/
int
d_jit_s390x_emit_cg(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
)
{
    if ( (_disp < -524288) ||
         (_disp > 524287) )
    {
        return -1;
    }

    return d_jit_s390x_rxy(_buf,
                           0xE3,
                           _r1,
                           _disp,
                           _index,
                           _base,
                           0x20);
}

/*
d_jit_s390x_emit_ly
  An RXY-format instruction: opcode 0xE3/0x58. -1 when _disp is below -524288 or
_disp exceeds 524287.
*/
int
d_jit_s390x_emit_ly(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
)
{
    if ( (_disp < -524288) ||
         (_disp > 524287) )
    {
        return -1;
    }

    return d_jit_s390x_rxy(_buf,
                           0xE3,
                           _r1,
                           _disp,
                           _index,
                           _base,
                           0x58);
}

/*
d_jit_s390x_emit_sty
  An RXY-format instruction: opcode 0xE3/0x50. -1 when _disp is below -524288 or
_disp exceeds 524287.
*/
int
d_jit_s390x_emit_sty(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
)
{
    if ( (_disp < -524288) ||
         (_disp > 524287) )
    {
        return -1;
    }

    return d_jit_s390x_rxy(_buf,
                           0xE3,
                           _r1,
                           _disp,
                           _index,
                           _base,
                           0x50);
}

/*
d_jit_s390x_emit_lay
  An RXY-format instruction: opcode 0xE3/0x71. -1 when _disp is below -524288 or
_disp exceeds 524287.
*/
int
d_jit_s390x_emit_lay(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
)
{
    if ( (_disp < -524288) ||
         (_disp > 524287) )
    {
        return -1;
    }

    return d_jit_s390x_rxy(_buf,
                           0xE3,
                           _r1,
                           _disp,
                           _index,
                           _base,
                           0x71);
}

/*
d_jit_s390x_emit_lgf
  An RXY-format instruction: opcode 0xE3/0x14. -1 when _disp is below -524288 or
_disp exceeds 524287.
*/
int
d_jit_s390x_emit_lgf(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
)
{
    if ( (_disp < -524288) ||
         (_disp > 524287) )
    {
        return -1;
    }

    return d_jit_s390x_rxy(_buf,
                           0xE3,
                           _r1,
                           _disp,
                           _index,
                           _base,
                           0x14);
}

/*
d_jit_s390x_emit_llgf
  An RXY-format instruction: opcode 0xE3/0x16. -1 when _disp is below -524288 or
_disp exceeds 524287.
*/
int
d_jit_s390x_emit_llgf(
    dj_jit_buffer* _buf,
    int            _r1,
    int32_t        _disp,
    int            _index,
    int            _base
)
{
    if ( (_disp < -524288) ||
         (_disp > 524287) )
    {
        return -1;
    }

    return d_jit_s390x_rxy(_buf,
                           0xE3,
                           _r1,
                           _disp,
                           _index,
                           _base,
                           0x16);
}


//==============================================================================
// 11. CONTROL TRANSFER
//==============================================================================

/*
d_jit_s390x_emit_brc
  An RI-format relative branch: opcode 0xA7/0x4, linked to the label.
*/
int
d_jit_s390x_emit_brc(
    dj_jit_buffer* _buf,
    unsigned       _mask,
    dj_jit_label*  _target
)
{
    return d_jit_s390x_bri(_buf,
                           0xA7,
                           (int)_mask,
                           0x4,
                           _target);
}

/*
d_jit_s390x_emit_brcl
  An RIL-format relative branch: opcode 0xC0/0x4, linked to the label.
*/
int
d_jit_s390x_emit_brcl(
    dj_jit_buffer* _buf,
    unsigned       _mask,
    dj_jit_label*  _target
)
{
    return d_jit_s390x_bril(_buf,
                            0xC0,
                            (int)_mask,
                            0x4,
                            _target);
}

/*
d_jit_s390x_emit_je
  As d_jit_s390x_emit_brc(_buf, D_JIT_S390X_CC_EQ, _target).
*/
int
d_jit_s390x_emit_je(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_s390x_emit_brc(_buf,
                                D_JIT_S390X_CC_EQ,
                                _target);
}

/*
d_jit_s390x_emit_jne
  As d_jit_s390x_emit_brc(_buf, D_JIT_S390X_CC_NE, _target).
*/
int
d_jit_s390x_emit_jne(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_s390x_emit_brc(_buf,
                                D_JIT_S390X_CC_NE,
                                _target);
}

/*
d_jit_s390x_emit_jlt
  As d_jit_s390x_emit_brc(_buf, D_JIT_S390X_CC_LT, _target).
*/
int
d_jit_s390x_emit_jlt(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_s390x_emit_brc(_buf,
                                D_JIT_S390X_CC_LT,
                                _target);
}

/*
d_jit_s390x_emit_jgt
  As d_jit_s390x_emit_brc(_buf, D_JIT_S390X_CC_GT, _target).
*/
int
d_jit_s390x_emit_jgt(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_s390x_emit_brc(_buf,
                                D_JIT_S390X_CC_GT,
                                _target);
}

/*
d_jit_s390x_emit_jle
  As d_jit_s390x_emit_brc(_buf, D_JIT_S390X_CC_LE, _target).
*/
int
d_jit_s390x_emit_jle(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_s390x_emit_brc(_buf,
                                D_JIT_S390X_CC_LE,
                                _target);
}

/*
d_jit_s390x_emit_jge
  As d_jit_s390x_emit_brc(_buf, D_JIT_S390X_CC_GE, _target).
*/
int
d_jit_s390x_emit_jge(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_s390x_emit_brc(_buf,
                                D_JIT_S390X_CC_GE,
                                _target);
}

/*
d_jit_s390x_emit_jmp
  As d_jit_s390x_emit_brc(_buf, D_JIT_S390X_CC_ALWAYS, _target).
*/
int
d_jit_s390x_emit_jmp(
    dj_jit_buffer* _buf,
    dj_jit_label*  _target
)
{
    return d_jit_s390x_emit_brc(_buf,
                                D_JIT_S390X_CC_ALWAYS,
                                _target);
}

/*
d_jit_s390x_emit_brasl
  An RIL-format relative branch: opcode 0xC0/0x5, linked to the label.
*/
int
d_jit_s390x_emit_brasl(
    dj_jit_buffer* _buf,
    int            _r1,
    dj_jit_label*  _target
)
{
    return d_jit_s390x_bril(_buf,
                            0xC0,
                            _r1,
                            0x5,
                            _target);
}

/*
d_jit_s390x_emit_basr
  An RR-format instruction: opcode 0x0D.
*/
int
d_jit_s390x_emit_basr(
    dj_jit_buffer* _buf,
    int            _r1,
    int            _r2
)
{
    return d_jit_s390x_rr(_buf,
                          0x0D,
                          _r1,
                          _r2);
}

/*
d_jit_s390x_emit_bcr
  An RR-format instruction: opcode 0x07.
*/
int
d_jit_s390x_emit_bcr(
    dj_jit_buffer* _buf,
    unsigned       _mask,
    int            _r2
)
{
    return d_jit_s390x_rr(_buf,
                          0x07,
                          (int)_mask,
                          _r2);
}

/*
d_jit_s390x_emit_br
  An RR-format instruction: opcode 0x07.
*/
int
d_jit_s390x_emit_br(
    dj_jit_buffer* _buf,
    int            _r2
)
{
    return d_jit_s390x_rr(_buf,
                          0x07,
                          0xF,
                          _r2);   // bcr 15, r2
}

/*
d_jit_s390x_emit_nop
  An RR-format instruction: opcode 0x07.
*/
int
d_jit_s390x_emit_nop(
    dj_jit_buffer* _buf
)
{
    return d_jit_s390x_rr(_buf,
                          0x07,
                          0x0,
                          0);     // bcr 0, 0
}


//==============================================================================
// 12. DIAGNOSTICS
//==============================================================================

/*
d_jit_s390x_reg_name
  The name from a table of the sixteen general registers, indexed by the number;
"?" outside it.
*/
const char*
d_jit_s390x_reg_name(
    int _reg
)
{
    static const char* const names[16] = {
        "%r0",  "%r1",  "%r2",  "%r3",  "%r4",  "%r5",  "%r6",  "%r7",
        "%r8",  "%r9",  "%r10", "%r11", "%r12", "%r13", "%r14", "%r15"
    };

    return ( (_reg >= 0) &&
             (_reg < 16) ) ? names[_reg] : "?";
}
