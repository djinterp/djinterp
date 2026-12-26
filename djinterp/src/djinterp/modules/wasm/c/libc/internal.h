/*******************************************************************************
* djinterp [wasm]                                                     internal.h
*
* What the library's sources share and a program never sees: the host's
* imports, as the library calls them, and the few functions one source
* gives another.
*   Each import comes from the module "env", and is listed in imports.txt,
* the link's allow-list. The library calls none of them while a module is
* being instantiated: it has no start function and no static initializer
* that calls out, so an import is first called from a program's first
* exported call.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/wasm/c/libc/internal.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.12.25
*******************************************************************************/

#ifndef DJINTERP_C_WASM_LIBC_INTERNAL_H
#define DJINTERP_C_WASM_LIBC_INTERNAL_H 1

#include <stddef.h>  // size_t
#include <stdint.h>  // int32_t, int64_t, uint32_t
#include <stdio.h>   // FILE


//==============================================================================
// 1.  THE HOST'S IMPORTS
//==============================================================================

// D_LIBC_HOST_IMPORT
//   macro: marks a declaration as an import from the host's "env" module,
// by its name.
#define D_LIBC_HOST_IMPORT(name)                                               \
    __attribute__((import_module("env"), import_name(#name)))

/**
 * @brief Writes bytes to one of the host's streams.
 *
 * @param[in] _stream  1 for standard output, 2 for standard error.
 * @param[in] _bytes   the bytes.
 * @param[in] _size    their count.
 * @return `_size` when the host took them all, fewer when it had nowhere to
 *         put the rest, and -1 for no such stream.
 */
D_LIBC_HOST_IMPORT(d_host_write)
int32_t
d_host_write(
    int32_t     _stream,
    const void* _bytes,
    uint32_t    _size
);

/**
 * @brief Copies the value of an environment variable: at most `_size` - 1
 *        bytes and a NUL.
 *
 * @param[in]  _name   the variable's name.
 * @param[out] _value  receives the value and its NUL.
 * @param[in]  _size   `_value`'s size in bytes.
 * @return -1 when the variable is unset; otherwise its whole length, which is
 *         `_size` or more when the copy was cut short.
 */
D_LIBC_HOST_IMPORT(d_host_getenv)
int32_t
d_host_getenv(
    const char* _name,
    char*       _value,
    uint32_t    _size
);

/**
 * @brief Reads one of the host's clocks, in nanoseconds.
 *
 * @param[in] _which  0 for the real time, 1 for the monotonic count.
 * @return for 0, nanoseconds since 1970-01-01 00:00 UTC; for 1, nanoseconds
 *         from an unspecified start; -1 when the host has no such clock.
 */
D_LIBC_HOST_IMPORT(d_host_clock)
int64_t
d_host_clock(
    int32_t _which
);

/**
 * @brief Copies bytes of a file the host holds.
 *
 * @param[in]  _name    the file's name, as the host holds it.
 * @param[in]  _offset  the byte to start from.
 * @param[out] _bytes   receives the bytes.
 * @param[in]  _size    the most bytes to copy.
 * @return the count copied, 0 at the end; -1 when the host has no such file,
 *         and -2 when it holds no files at all.
 */
D_LIBC_HOST_IMPORT(d_host_read)
int32_t
d_host_read(
    const char* _name,
    uint32_t    _offset,
    void*       _bytes,
    uint32_t    _size
);

/**
 * @brief Says why the module stops, just before it traps.
 *
 * @param[in] _why   the reason, as text not ended by a NUL.
 * @param[in] _size  its length in bytes.
 */
D_LIBC_HOST_IMPORT(d_host_abort)
void
d_host_abort(
    const char* _why,
    uint32_t    _size
);

/**
 * @brief Writes a real as printf's conversion `_conv` would.
 *
 * @param[in]  _value      the real.
 * @param[in]  _conv       the conversion: 'e', 'E', 'f', 'F', 'g', 'G', 'a' or
 *                         'A'.
 * @param[in]  _precision  the precision, or -1 for the default.
 * @param[in]  _flags      '+' as 1, ' ' as 2 and '#' as 4, or'd together.
 * @param[out] _out        receives the text and its NUL.
 * @param[in]  _capacity   `_out`'s size in bytes.
 * @return the length it would have written, without the NUL.
 */
D_LIBC_HOST_IMPORT(gt_host_format_real)
int
gt_host_format_real(
    double _value,
    int    _conv,
    int    _precision,
    int    _flags,
    char*  _out,
    int    _capacity
);

/**
 * @brief Reads a real as strtod does.
 *
 * @param[in]  _text      the text.
 * @param[out] _consumed  receives the count of characters read, 0 for none.
 * @param[out] _range     receives 1 when the value overflowed or underflowed,
 *                        0 otherwise.
 * @return the value.
 */
D_LIBC_HOST_IMPORT(gt_host_strtod)
double
gt_host_strtod(
    const char* _text,
    int*        _consumed,
    int*        _range
);


//==============================================================================
// 2.  THE LIBRARY'S KNOBS
//==============================================================================

// D_CFG_WASM_REALS_C
//   constant: D_CFG_WASM_REALS's value for this library's own conversions.
#define D_CFG_WASM_REALS_C    0

// D_CFG_WASM_REALS_HOST
//   constant: D_CFG_WASM_REALS's value for the host's conversions.
#define D_CFG_WASM_REALS_HOST 1

// D_CFG_WASM_REALS
//   knob: where a real becomes text, and text a real: D_CFG_WASM_REALS_C
// (the default), in this library, exactly; or D_CFG_WASM_REALS_HOST, through
// the host's gt_host_format_real and gt_host_strtod, as modules built before
// did. A build sets it with -D.
#ifndef D_CFG_WASM_REALS
    #define D_CFG_WASM_REALS D_CFG_WASM_REALS_C
#endif  // D_CFG_WASM_REALS


//==============================================================================
// 3.  BETWEEN THE LIBRARY'S SOURCES
//==============================================================================

// D_LIBC_DECIMAL_DIGITS
//   constant: the room of the decimal printf, strtof and strtod use: enough
// to hold exactly any double, and any value halfway between two doubles,
// whose digits are at most 768.
#define D_LIBC_DECIMAL_DIGITS 800

// D_LIBC_DECIMAL_WIDE
//   constant: the room of strtold's decimal: enough to hold exactly any value
// halfway between two long doubles of 113 bits, whose digits are at most
// 11,564, so that a rounding of one is never cut short.
#define D_LIBC_DECIMAL_WIDE 11600

// D_LIBC_DECIMAL_SPARE
//   constant: the bytes past its room that a decimal's storage holds, so
// that a shift up writes the digits it adds in place: 2^28, the most one
// shift multiplies by, has nine.
#define D_LIBC_DECIMAL_SPARE 9

// dj_libc_decimal
//   struct: a decimal of up to room digits, held in storage its maker gives,
// of room + D_LIBC_DECIMAL_SPARE bytes.
struct dj_libc_decimal
{
    unsigned char* d;      // the digits, 0 to 9
    int            room;   // the most digits it keeps
    int            nd;     // how many; none is 0
    int            dp;     // the point: the value is 0.d[0]d[1]... * 10^dp
    int            trunc;  // nonzero digits were dropped past the last
};

// real.c
/**
 * @brief The decimal digits of a double, exactly.
 *
 * @param[out] _a  receives the digits.
 * @param[in]  _x  the double; finite and not negative.
 */
void
d_libc_decimal_from_double(
    struct dj_libc_decimal* _a,
    double                  _x
);

/**
 * @brief The decimal digits of a long double, exactly.
 *
 * @param[out] _a   receives the digits; of D_LIBC_DECIMAL_WIDE's room.
 * @param[in]  _hi  the high half of its bits, binary128's; finite, and the
 *                  sign apart.
 * @param[in]  _lo  the low half.
 */
void
d_libc_decimal_from_long(
    struct dj_libc_decimal* _a,
    uint64_t                _hi,
    uint64_t                _lo
);

/**
 * @brief Rounds a decimal to a number of digits, half to even.
 *
 * @param[in,out] _a   the decimal.
 * @param[in]     _nd  the digits it keeps.
 */
void
d_libc_decimal_round(
    struct dj_libc_decimal* _a,
    int                     _nd
);

/**
 * @brief strtof's reading of a real, exact.
 *
 * @param[in]  _text   the text.
 * @param[out] _end    receives where the reading stopped; may be `NULL`.
 * @param[out] _range  set on overflow, and when the value rounded to the
 *                     float's precision is below the least normal float and
 *                     the float is not exact.
 * @return the float nearest the text's value.
 */
float
d_libc_read_float(
    const char* _text,
    char**      _end,
    int*        _range
);

/**
 * @brief strtod's reading of a real, exact.
 *
 * @param[in]  _text   the text.
 * @param[out] _end    receives where the reading stopped; may be `NULL`.
 * @param[out] _range  set on overflow, and when the value rounded to the
 *                     double's precision is below the least normal double
 *                     and the double is not exact.
 * @return the double nearest the text's value.
 */
double
d_libc_read_real(
    const char* _text,
    char**      _end,
    int*        _range
);

/**
 * @brief strtold's reading of a real, exact.
 *
 * @param[in]  _text   the text.
 * @param[out] _end    receives where the reading stopped; may be `NULL`.
 * @param[out] _range  set on overflow, and when the value rounded to the
 *                     long double's precision is below the least normal long
 *                     double and the long double is not exact.
 * @return the long double nearest the text's value.
 */
long double
d_libc_read_long(
    const char* _text,
    char**      _end,
    int*        _range
);

// stdio.c and file.c: a stream. Standard output and standard error are the
// host's streams 1 and 2; a file the host holds is read through
// d_host_read, a buffer at a time, and never written.
// D_LIBC_STREAM_FILE
//   constant: a stream's handle when it is a file's.
#define D_LIBC_STREAM_FILE 0

// D_LIBC_READ_AHEAD
//   constant: the bytes a file stream reads ahead.
#define D_LIBC_READ_AHEAD  512u

struct dj_libc_stream
{
    int32_t        handle;  // 1 or 2, the host's; D_LIBC_STREAM_FILE a file
    int            error;   // set by a call that failed, until clearerr
    int            eof;     // set by a read that met the end, until clearerr
    char*          name;    // a file's name, as the host holds it
    unsigned char* buffer;  // a file's bytes, read ahead
    uint32_t       base;    // the place in the file of buffer[0]
    uint32_t       held;    // the bytes in the buffer
    uint32_t       at;      // the next of them to give
    int            pushed;  // ungetc's byte, or EOF
};

// stdio.c
/**
 * @brief Writes bytes to a stream.
 *
 * @param[in,out] _stream  the stream; its error is set when the host takes
 *                         fewer than `_size` bytes.
 * @param[in]     _bytes   the bytes.
 * @param[in]     _size    how many.
 * @return how many the host took; fewer than `_size` sets errno too.
 */
size_t
d_libc_write(
    FILE*       _stream,
    const void* _bytes,
    size_t      _size
);

// stdlib.c
/**
 * @brief Tells the host why the program stops, then traps.
 *
 * @param[in] _why   the reason, not ended by a NUL.
 * @param[in] _size  its length in bytes.
 */
__attribute__((noreturn))
void
d_libc_stop(
    const char* _why,
    size_t      _size
);


#endif  // DJINTERP_C_WASM_LIBC_INTERNAL_H
