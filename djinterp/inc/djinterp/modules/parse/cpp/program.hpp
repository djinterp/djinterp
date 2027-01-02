/*******************************************************************************
* djinterp [parse]                                                   program.hpp
*
*   The C++ face of the instruction stream declared in program.h.
*   `instr` is an ALIAS, not a derived type.  That is deliberate: a program is
* an array of instructions, and forming a pointer to a derived type over an
* array of its base is the one thing a zero-overhead layer over C must not do.
* Everything an instruction needs is a field read or a free function, so there
* is nothing a wrapper would buy that would be worth that.
*
*   `DProgram` does derive, adds no data member, and is asserted
* layout-identical - so a C driver runs a C++-built program by taking its
* address.  It iterates as a range of instructions, so a backend walks it with
* a range-for and gets raw PODs.
*
*   The instruction is asserted a literal type here, which is the compile-time
* door: a static array of them is a constant expression, and a family whose
* operands are all immediates and branch targets can therefore have its program
* built at compile time and its pool left empty.
*
* HOW TO USE
* ----------
*   Build a DProgram of instructions, run it on a machine, and write it out or
* read it back where transport is configured.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   The D_CFG_ knobs it reads, each described where it is set:
* D_CFG_PARSE_PROGRAM_HEAP and D_CFG_PARSE_PROGRAM_TRANSPORT, set in
* modules/parse/config/c/cfg_parse.h.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/parse/cpp/program.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE INSTRUCTION
    ---------------
    1.  Types
         1.  instr
         2.  DOperand
         3.  DOpShape
    2.  Construction
         1.  make_instr
2.  THE PROGRAM
    -----------
    1.  The container
         1.  DProgram
    2.  Self-contained storage
         1.  DFixedProgram
    3.  Layout guarantees
*/

#ifndef DJINTERP_PARSE_PROGRAM_HPP
#define DJINTERP_PARSE_PROGRAM_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::is_standard_layout, std::is_trivial
// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "./charset.hpp"              // parse::charset, and NS_PARSE
#include "./diagnostic.hpp"           // parse::diagnostics
#include "./machine.hpp"              // parse::op_set
#include "./pool.hpp"                 // parse::pool
#include "../c/program.h"             // the C IR this layer faces
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t,
                                                       // int32_t, uint16_t,
                                                       // uint32_t, ...


NS_DJINTERP
NS_PARSE


//==============================================================================
// 1.  THE INSTRUCTION
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// instr
//   type: one instruction, unchanged.  An alias rather than a derived type, so
// an array of them is an array of exactly the type the C side stores and a
// backend may walk it with a plain pointer.
using DInstr = ::dj_parse_instr;

// 1.1.2
// DOperand
//   enum: what an operand of a given opcode means.  A scoped enum over the C
// kinds, with the same underlying width.
enum class DOperand : re_std::uint8_t
{
    none    = D_PARSE_OPERAND_NONE,
    imm     = D_PARSE_OPERAND_IMM,
    target  = D_PARSE_OPERAND_TARGET,
    charset = D_PARSE_OPERAND_CHARSET,
    name    = D_PARSE_OPERAND_NAME,
    blob    = D_PARSE_OPERAND_BLOB
};

// 1.1.3
// DOpShape
//   type: what one opcode's two operands mean.  A family declares a static
// array of these beside its opcode enum; that declaration is what lets
// verification and disassembly be written once for every family.
using DOpShape = ::dj_parse_op_shape;

// shape
//   function: an DOpShape for two operand kinds, so a family's table reads as
// intent rather than as integers.
constexpr
DOpShape shape(
    DOperand _a = DOperand::none,
    DOperand _b = DOperand::none
) noexcept
{
    return DOpShape{ static_cast<re_std::uint8_t>(_a),
                     static_cast<re_std::uint8_t>(_b) };
}

// 1.2    Construction
//------------------------------------------------------------------------------
// 1.2.1
// make_instr
//   function: one instruction as a constant expression.  The spelling a
// compile-time program is built from.
constexpr
DInstr make_instr(
    int             _op,
    re_std::int32_t _a = D_PARSE_NO_OPERAND,
    re_std::int32_t _b = D_PARSE_NO_OPERAND
) noexcept
{
    return DInstr{ static_cast<re_std::uint16_t>(_op), 0u, _a, _b };
}


//==============================================================================
// 2.  THE PROGRAM
//==============================================================================

// 2.1    The container
//------------------------------------------------------------------------------
// 2.1.1
// DProgram
//   class: an instruction stream, its operand pool, and the identity of the
// opcode space it is written in, with lifetime.  Move-only, for the same
// reason a pool is: an operand index refers into exactly one pool.
class DProgram : public dj_parse_program
{
public:
    using value_type     = DInstr;
    using const_iterator = const DInstr*;

    // DProgram
    //   constructor: an empty program over one opcode space, owning nothing.
    explicit
    DProgram(
        re_std::uint16_t _family = 0u
    ) noexcept
    {
        d_parse_program_init(this, _family, nullptr, 0u);
    }

    // DProgram
    //   constructor: a program over a caller-supplied instruction array.  The
    // pool is left empty; bind one through strings() if the family's operands
    // need it.
    DProgram(
        re_std::uint16_t _family,
        DInstr*          _code,
        re_std::uint32_t _capacity
    ) noexcept
    {
        d_parse_program_init(this, _family, _code, _capacity);
    }

    DProgram(
        const DProgram& _other
    ) = delete;
    DProgram& operator=(
        const DProgram& _other
    ) = delete;

    // DProgram
    //   constructor: takes over another program's storage and ownership.
    DProgram(
        DProgram&& _other
    ) noexcept
        : dj_parse_program(_other)
    {
        d_parse_program_init(&_other, _other.family, nullptr, 0u);
    }

    // operator=
    //   function: releases this program, then takes over another's.
    DProgram&
    operator=(
        DProgram&& _other
    ) noexcept
    {
        // guard against self-move, which would release the storage being taken
        if (this != &_other)
        {
            d_parse_program_release(this);

            static_cast<dj_parse_program&>(*this) = _other;

            d_parse_program_init(&_other, _other.family, nullptr, 0u);
        }

        return *this;
    }

    // ~program
    //   destructor: releases any storage this program owns, its pool included.
    ~DProgram() noexcept
    {
        d_parse_program_release(this);
    }

#if (D_INTERNAL_PARSE_PROGRAM_HEAP == 1)
    // reserve
    //   function: replaces this program's storage with storage it allocates
    // and owns, pool included, which then grows on demand.
    D_NODISCARD bool reserve(
        re_std::uint32_t _capacity = 0u
    ) noexcept
    {
        const re_std::uint16_t space = family;

        d_parse_program_release(this);

        return (d_parse_program_init_heap(this, space, _capacity) == 0);
    }
#endif  // D_INTERNAL_PARSE_PROGRAM_HEAP

    // emit
    //   function: appends one instruction and returns where it landed, or -1.
    // The returned counter is what a forward branch is patched at later.
    re_std::int32_t emit(
        int             _op,
        re_std::int32_t _a = D_PARSE_NO_OPERAND,
        re_std::int32_t _b = D_PARSE_NO_OPERAND
    ) noexcept
    {
        return d_parse_program_emit(this, _op, _a, _b);
    }

    // patch
    //   function: replaces the operands of an instruction already emitted.
    // Pass D_PARSE_KEEP for an operand that should not change.
    D_NODISCARD bool patch(
        re_std::int32_t _pc,
        re_std::int32_t _a,
        re_std::int32_t _b = D_PARSE_KEEP
    ) noexcept
    {
        return (d_parse_program_patch(this, _pc, _a, _b) == 0);
    }

    // intern
    //   function: interns a character class and returns the operand index.
    re_std::uint32_t intern(
        const dj_parse_charset& _set
    ) noexcept
    {
        return d_parse_program_intern_charset(this, &_set);
    }

    // intern
    //   function: interns a name and returns the operand index.
    re_std::uint32_t intern(
        const char* _name
    ) noexcept
    {
        return d_parse_program_intern_name(this, _name);
    }

    // at
    //   accessor: the instruction at a counter, or null.
    const DInstr* at(
        re_std::int32_t _pc
    ) const noexcept
    {
        return d_parse_program_at(this, _pc);
    }

    // set_at
    //   accessor: an interned class by operand index, or null.
    const dj_parse_charset* set_at(
        re_std::uint32_t _index
    ) const noexcept
    {
        return d_parse_program_charset(this, _index);
    }

    // name_at
    //   accessor: an interned name by operand index, or "".  Never null.
    const char* name_at(
        re_std::uint32_t _index
    ) const noexcept
    {
        return d_parse_program_name(this, _index);
    }

    // verify
    //   function: checks this program against the registry that will run it
    // and the operand shapes its family declares, reporting every problem
    // found and annotating every branch target.
    D_NODISCARD bool verify(
        const dj_parse_op_set& _ops,
        const DOpShape*        _shapes,
        re_std::uint32_t       _shapes_n,
        dj_parse_diag_sink*    _diag = nullptr
    ) noexcept
    {
        return (d_parse_program_verify(this,
                                       &_ops,
                                       _shapes,
                                       _shapes_n,
                                       _diag) == 0);
    }

    // verified
    //   accessor: whether verify has passed since the last edit.
    D_CONSTEXPR_CPP14
    bool verified() const noexcept
    {
        return ((flags & D_PARSE_PROGRAM_VERIFIED) != 0u);
    }

    // digest
    //   accessor: a 64-bit key over the whole artifact - family, entry,
    // instructions, and pool.  Stable across a rebuild and across verification,
    // which is what makes it usable as a cache key.
    re_std::uint64_t digest() const noexcept
    {
        return d_parse_program_hash(this);
    }

#if (D_INTERNAL_PARSE_PROGRAM_TRANSPORT == 1)
    // write
    //   function: writes this program in the transport format, or measures it
    // when _out is null.  A return greater than _size means nothing was
    // written and the caller should retry with that size.
    std::size_t write(
        void*       _out,
        std::size_t _size
    ) const noexcept
    {
        return d_parse_program_write(this, _out, _size);
    }

    // read
    //   function: replaces this program with one read from a buffer.  The
    // buffer is untrusted and fully checked.
    D_NODISCARD bool read(
        const void*         _in,
        std::size_t         _size,
        dj_parse_diag_sink* _diag = nullptr
    ) noexcept
    {
        return (d_parse_program_read(this, _in, _size, _diag) == 0);
    }
#endif  // D_INTERNAL_PARSE_PROGRAM_TRANSPORT

    // size
    //   accessor: how many instructions the program holds.
    D_CONSTEXPR_CPP14
    re_std::uint32_t size() const noexcept
    {
        return count;
    }

    // empty
    //   accessor: whether the program holds any instruction.
    D_CONSTEXPR_CPP14
    bool empty() const noexcept
    {
        return (count == 0u);
    }

    // space
    //   accessor: which private opcode space this program is written in.
    D_CONSTEXPR_CPP14
    re_std::uint16_t space() const noexcept
    {
        return family;
    }

    // begin
    //   accessor: a pointer to the first instruction.
    D_CONSTEXPR_CPP14
    const_iterator begin() const noexcept
    {
        return code;
    }

    // end
    //   accessor: a pointer one past the last instruction.
    D_CONSTEXPR_CPP14
    const_iterator end() const noexcept
    {
        return (code != nullptr) ? (code + count) : nullptr;
    }

    // strings
    //   accessor: the operand pool, for a caller interning directly.
    D_CONSTEXPR_CPP14
    dj_parse_pool& strings() noexcept
    {
        return pool;
    }
};

// 2.2    Self-contained storage
//------------------------------------------------------------------------------
// 2.2.1
// DFixedProgram
//   class: a program carrying its own instruction array and pool, for a stage
// that must not allocate - a program whose size is known, or one built on a
// target with no allocator at all.
template<re_std::uint32_t Capacity,
         re_std::uint32_t PoolBytes    = 256u,
         re_std::uint32_t PoolEntries = 16u>
class DFixedProgram : public DProgram
{
public:
    // DFixedProgram
    //   constructor: binds the embedded storage as this program's.
    explicit DFixedProgram(
        re_std::uint16_t _family = 0u
    ) noexcept
    {
        d_parse_program_init(this, _family, m_code, Capacity);
        d_parse_pool_init(&this->pool,
                          m_bytes,
                          PoolBytes,
                          m_entries,
                          PoolEntries);
    }

private:
    DInstr              m_code[Capacity];
    char               m_bytes[PoolBytes];
    dj_parse_pool_entry m_entries[PoolEntries];
};

// 2.3    Layout guarantees
//------------------------------------------------------------------------------
//   The instruction assertions are the load-bearing ones: everything the
// pipeline above expects of a program - that it copies, hashes, serialises,
// crosses the language boundary, and can live in static storage - follows
// from the instruction being a trivial, standard-layout, twelve-byte POD.
D_STATIC_ASSERT(sizeof(DInstr) == 12u,
                "an instruction is twelve bytes: opcode, flags, and two "
                "operands, with no padding");
D_STATIC_ASSERT(std::is_trivial<DInstr>::value,
                "an instruction must remain trivial, or a program stops being "
                "memcpy-able");
D_STATIC_ASSERT(std::is_standard_layout<DInstr>::value,
                "an instruction must remain standard-layout, or its written "
                "form stops matching its stored form");
D_STATIC_ASSERT(make_instr(0, 1, 2).a == 1,
                "an instruction must remain constructible in a constant "
                "expression, or a program cannot be built at compile time");
D_STATIC_ASSERT(std::is_trivially_destructible<DInstr>::value,
                "an instruction must remain trivially destructible, so a "
                "program may live in static storage");
D_STATIC_ASSERT(sizeof(DProgram) == sizeof(dj_parse_program),
                "parse::program must add no data member");
D_STATIC_ASSERT(alignof(DProgram) == alignof(dj_parse_program),
                "parse::program must add no data member");
D_STATIC_ASSERT(std::is_standard_layout<DProgram>::value,
                "parse::program must remain standard-layout");

NS_END  // parse
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARSE_PROGRAM_HPP
