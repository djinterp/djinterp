/*******************************************************************************
* djinterp [parsegen.vparse]                                             peg.cpp
*
* Definitions for `peg.hpp`: the operators, the driver, and the profile and
* the memo a run can keep.
*   The family's state is the run's, reached through machine::ext; the
* operators read and write it, and nothing else does. A profile is counted
* in the driver before each dispatch, as the trace is written, and where the
* call stack changes - CALL and MEMO, RETURN, and a backtrack - so each
* call's steps are known when it closes. The memo is the state's too: a MEMO
* that enters its rule leaves a pending result at its call's depth, a RETURN
* at that depth keeps the success, and a backtrack below it the failure.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/modules/parsegen/cpp/vparse/peg.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.19
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "djinterp/modules/parsegen/cpp/vparse/peg.hpp"  // corresponding header
#if D_ENV_LANG_IS_CPP11_OR_HIGHER  // the floor its header has

// std
#include <algorithm>  // std::binary_search, std::max, std::min, std::sort,
                      // std::unique
#include <cstddef>    // std::ptrdiff_t, std::size_t
#include <string>     // std::string, std::to_string
#include <vector>     // std::vector
// re_std
#include "re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t


NS_DJINTERP
NS_PARSEGEN
NS_VPARSE

namespace peg
{

namespace
{

// DCounter
//   struct: a profile while it is counted: the profile, whose code each
// address is, which cells and which calls the run has come to - a bit for
// each position, in each rule, made when the rule first needs them - and
// the calls open now, one for each return address on the call stack.
struct DCounter
{
    // DOpenCall
    //   struct: a call on the stack: its rule (-1 for none), the steps run
    // when it was made, and whether the rule was called at its position
    // before.
    struct DOpenCall
    {
        int         m_rule;
        std::size_t m_made;
        bool        m_repeat;
    };

    DProfile*                                  m_out       = nullptr;
    std::vector<int>                           m_owner;
    std::size_t                                m_positions = 0u;
    std::vector<std::vector<re_std::uint64_t>> m_stepped;
    std::vector<std::vector<re_std::uint64_t>> m_called;
    std::vector<std::size_t>                   m_touched_by;
    std::vector<std::size_t>                   m_arrivals_at;
    std::vector<std::size_t>                   m_touched_at;
    std::vector<DOpenCall>                     m_open;
    int                                        m_last_rule = -1;
    int                                        m_last_off  = -1;
};

// UNKNOWN
//   constant: the end of a result the memo does not keep.
const int UNKNOWN = -2;

// FAILED
//   constant: the end of a result that is the rule's failure.
const int FAILED = -1;

// MEMO_PAGE
//   constant: how many positions one page of a rule's results covers.
const std::size_t MEMO_PAGE = 256u;

// DKept
//   struct: a rule's result at a position, as the memo keeps it: where it
// ended - FAILED where it failed, UNKNOWN where nothing is kept - and the
// captures it made, as a range of the memo's pool.
struct DKept
{
    int         m_end;
    std::size_t m_from;
    std::size_t m_count;
};

// DMemoPage
//   type: MEMO_PAGE results of one rule, at consecutive positions.
using DMemoPage = std::vector<DKept>;

// DMemoTable
//   struct: the memo's results, by rule and position: for each address a
// MEMO has called, a page for each MEMO_PAGE positions of the input, made
// when the first result in it is kept. A parse moves through the input, so
// the results it looks up are near the last it kept; and a rule called in
// one part of the input costs pages there alone.
struct DMemoTable
{
    std::vector<std::vector<DMemoPage>> m_pages;
    std::size_t                         m_used = 0u;
};

// DPending
//   struct: a MEMO whose rule is running: the rule and the position its
// result is kept at, and the call and capture depths the MEMO was made at.
struct DPending
{
    int         m_start;
    int         m_off;
    std::size_t m_depth;
    std::size_t m_capdepth;
};

// DState
//   struct: this family's per-run state, reached through machine::ext.  The
// cursor (data / len / off) is seeded from the parse_state; the rest is the
// PEG machinery - call/return stack, backtrack stack, and the mark/capture
// stacks - with the memo, and the profile when one is counted.  TU-local.
struct DState
{
    // DBt
    //   struct: a backtrack point - resume ip, cursor, and the call / mark /
    // capture depths to unwind to.
    struct DBt
    {
        int         m_ip;
        int         m_off;
        std::size_t m_cdepth;
        std::size_t m_mdepth;
        std::size_t m_capdepth;
    };

    const DProgram*       m_prog = nullptr;
    const char*           m_data = nullptr;  // the input, from the parse_state
    int                   m_len  = 0;
    int                   m_off  = 0;        // the cursor
    int                   m_ip   = 0;
    std::vector<int>      m_calls;
    std::vector<DBt>      m_back;
    std::vector<int>      m_marks;
    std::vector<DCapture> m_caps;
    const DInstr*         m_cur  = nullptr;

    // the memo: results by rule and position, the captures they made, and
    // the MEMOs whose rules are running
    DMemoTable            m_memo;
    std::vector<DCapture> m_memo_caps;
    std::vector<DPending> m_memo_open;
    std::size_t           m_memo_hits   = 0u;
    std::size_t           m_memo_misses = 0u;
    std::size_t           m_positions   = 0u;

    // the profile being counted, if any
    DCounter*             m_count       = nullptr;
};

// self
//   function: the family state of the run on a machine.
inline
DState& self(
    DMachine& _m
)
{
    return *static_cast<DState*>(_m.m_ext);
}

/**
 * @brief Gives the result the memo keeps for a rule at a position.
 *
 * @param[in] _table  the memo.
 * @param[in] _start  the rule's first address.
 * @param[in] _off    the position.
 * @return the result, or `nullptr` where none is kept.
 */
const DKept* find_kept(
    const DMemoTable& _table,
    int               _start,
    int               _off
)
{
    const std::size_t rule = static_cast<std::size_t>(_start);
    const std::size_t page = static_cast<std::size_t>(_off) / MEMO_PAGE;

    // a rule with no page here keeps nothing here
    if ( (rule >= _table.m_pages.size())        ||
         (page >= _table.m_pages[rule].size())  ||
         (_table.m_pages[rule][page].empty()) )
    {
        return nullptr;
    }

    const DKept& found =
        _table.m_pages[rule][page][static_cast<std::size_t>(_off) % MEMO_PAGE];

    return (found.m_end == UNKNOWN) ? nullptr
                                    : &found;
}

/**
 * @brief Keeps a rule's result at a position.
 *
 * @param[in,out] _table      the memo.
 * @param[in]     _start      the rule's first address.
 * @param[in]     _off        the position; below `_positions`.
 * @param[in]     _value      the result.
 * @param[in]     _positions  how many positions the input has.
 * @post   The rule has a page at the position, made if it had none.
 */
void put_kept(
    DMemoTable&  _table,
    int          _start,
    int          _off,
    const DKept& _value,
    std::size_t  _positions
)
{
    const std::size_t rule = static_cast<std::size_t>(_start);
    const std::size_t page = static_cast<std::size_t>(_off) / MEMO_PAGE;

    // a rule the memo has kept nothing for: a row of pages, none made yet
    if (rule >= _table.m_pages.size())
    {
        _table.m_pages.resize(rule + 1u);
    }

    std::vector<DMemoPage>& row = _table.m_pages[rule];

    // the row covers every position
    if (row.empty())
    {
        row.resize((_positions + MEMO_PAGE - 1u) / MEMO_PAGE);
    }

    // the page's first result makes it
    if (row[page].empty())
    {
        row[page].assign(MEMO_PAGE,
                         DKept{ UNKNOWN, 0u, 0u });
    }

    DKept& slot = row[page][static_cast<std::size_t>(_off) % MEMO_PAGE];

    // a position kept for the first time
    if (slot.m_end == UNKNOWN)
    {
        _table.m_used++;
    }

    slot = _value;

    return;
}

/**
 * @brief Sets a position's bit in a rule's bits, and says whether it was set
 *        already.
 *
 * @param[in,out] _bits       the rule's bits; empty until the first is set,
 *                            when they are made for every position.
 * @param[in]     _at         the position; less than `_positions`.
 * @param[in]     _positions  how many positions there are.
 * @return whether the bit was set before.
 */
bool test_and_set(
    std::vector<re_std::uint64_t>& _bits,
    std::size_t                    _at,
    std::size_t                    _positions
)
{
    // a rule's first bit makes room for every position
    if (_bits.empty())
    {
        _bits.assign((_positions + 63u) / 64u,
                     0u);
    }

    const re_std::uint64_t bit  = static_cast<re_std::uint64_t>(1u)
                                      << (_at % 64u);
    re_std::uint64_t&      word = _bits[_at / 64u];
    const bool             was  = ((word & bit) != 0u);

    word |= bit;

    return was;
}

// rule_at
//   function: the rule whose code an address is, or -1 for none: the gate's,
// or an address outside the program.
int rule_at(
    const DCounter& _counter,
    int             _address
)
{
    const bool inside = ( (_address >= 0) &&
                          (static_cast<std::size_t>(_address) <
                           _counter.m_owner.size()) );

    return inside ? _counter.m_owner[static_cast<std::size_t>(_address)]
                  : -1;
}

/**
 * @brief Counts a call of a rule, and opens it where the rule runs.
 *
 * @param[in,out] _counter   the profile being counted.
 * @param[in]     _start     the address called.
 * @param[in]     _off       the position it is called at.
 * @param[in]     _answered  whether the memo answered the call, so that the
 *                           rule does not run.
 */
void count_call(
    DCounter& _counter,
    int       _start,
    int       _off,
    bool      _answered
)
{
    const int rule   = rule_at(_counter,
                               _start);
    bool      repeat = false;

    // a rule's call, and whether one came to this position before
    if (rule >= 0)
    {
        const std::size_t      index  = static_cast<std::size_t>(rule);
        DProfile::DRuleCounts& counts = _counter.m_out->m_rules[index];

        repeat = test_and_set(_counter.m_called[index],
                              static_cast<std::size_t>(_off),
                              _counter.m_positions);
        counts.m_calls++;

        // a call at a position the rule was called at before
        if (repeat)
        {
            counts.m_repeats++;
        }

        // the memo's answer, which runs nothing
        if (_answered)
        {
            counts.m_hits++;
        }
    }

    // a call the rule runs is open until it returns or is unwound
    if (!_answered)
    {
        _counter.m_open.push_back(DCounter::DOpenCall{ rule,
                                                       _counter.m_out->m_steps,
                                                       repeat });
    }

    return;
}

/**
 * @brief Closes the calls above a depth, adding the steps each repeat ran
 *        to its rule's.
 *
 * @param[in,out] _counter  the profile being counted.
 * @param[in]     _depth    the call stack's depth after: the calls above it
 *                          returned, were unwound, or saw the run end.
 */
void close_calls(
    DCounter&   _counter,
    std::size_t _depth
)
{
    // the innermost first
    while (_counter.m_open.size() > _depth)
    {
        const DCounter::DOpenCall done = _counter.m_open.back();

        _counter.m_open.pop_back();

        // the steps a repeat ran are the steps a memo would have saved
        if ( (done.m_repeat) &&
             (done.m_rule >= 0) )
        {
            _counter.m_out->m_rules[static_cast<std::size_t>(done.m_rule)]
                .m_repeat_steps += _counter.m_out->m_steps - done.m_made;
        }
    }

    return;
}

/**
 * @brief Keeps the result of the MEMO whose rule is returning: where it
 *        ended, and the captures it made.
 *
 * @param[in,out] _s  the run's state; its innermost pending MEMO is the one
 *                    whose rule is returning.
 * @post   The memo holds the result, its captures copied to the pool, and
 *         the MEMO is no longer pending.
 */
void keep_success(
    DState& _s
)
{
    const DPending       done  = _s.m_memo_open.back();
    const std::ptrdiff_t first = static_cast<std::ptrdiff_t>(done.m_capdepth);
    DKept                result;

    _s.m_memo_open.pop_back();

    result.m_end   = _s.m_off;
    result.m_from  = _s.m_memo_caps.size();
    result.m_count = _s.m_caps.size() - done.m_capdepth;

    // the captures the rule made, if it made any
    if (result.m_count != 0u)
    {
        _s.m_memo_caps.insert(_s.m_memo_caps.end(),
                              _s.m_caps.begin() + first,
                              _s.m_caps.end());
    }

    put_kept(_s.m_memo,
             done.m_start,
             done.m_off,
             result,
             _s.m_positions);

    return;
}

/**
 * @brief Keeps the failure of the innermost pending MEMO's rule, which a
 *        backtrack is unwinding.
 *
 * @param[in,out] _s  the run's state; it has a pending MEMO.
 * @post   The memo holds the failure, and the MEMO is no longer pending.
 */
void keep_failure(
    DState& _s
)
{
    const DPending done = _s.m_memo_open.back();
    DKept          result;

    _s.m_memo_open.pop_back();

    result.m_end   = FAILED;
    result.m_from  = 0u;
    result.m_count = 0u;

    put_kept(_s.m_memo,
             done.m_start,
             done.m_off,
             result,
             _s.m_positions);

    return;
}

// raise
//   function: a peak raised to a size it had not reached.
inline
void raise(
    std::size_t& _peak,
    std::size_t  _size
)
{
    // a size beyond the peak is the new peak
    if (_size > _peak)
    {
        _peak = _size;
    }

    return;
}

// fail
//   the PEG failure convention - backtrack (restoring cursor, call depth, and
// the mark/capture stacks), or halt unsuccessfully. A backtrack that unwinds
// the call a MEMO made is that rule failing where the MEMO was made, and is
// kept; one that unwinds a counted call closes it.
inline
void fail(
    DMachine& _m
)
{
    DState& s = self(_m);

    // nowhere to go back to: the run fails
    if (s.m_back.empty())
    {
        _m.m_ok     = false;
        _m.m_halted = true;

        return;
    }

    const DState::DBt b = s.m_back.back();

    s.m_back.pop_back();

    // every MEMO whose call this unwinds failed where it was made
    while ( (!s.m_memo_open.empty()) &&
            (s.m_memo_open.back().m_depth >= b.m_cdepth) )
    {
        keep_failure(s);
    }

    // and every counted call it unwinds closes
    if (s.m_count != nullptr)
    {
        close_calls(*s.m_count,
                    b.m_cdepth);
    }

    s.m_ip  = b.m_ip;
    s.m_off = b.m_off;
    s.m_calls.resize(b.m_cdepth);
    s.m_marks.resize(b.m_mdepth);
    s.m_caps.resize(b.m_capdepth);

    return;
}

// op_char
//   voperator: match the current literal char; advance or fail.
void op_char(
    DMachine& _m
)
{
    DState& s = self(_m);

    // the literal is next
    if ( (s.m_off < s.m_len) &&
         (s.m_data[s.m_off] == s.m_cur->m_ch) )
    {
        s.m_off += 1;
        s.m_ip  += 1;

        return;
    }

    fail(_m);

    return;
}

// op_any
//   voperator: consume any one char; fail only at end of input.
void op_any(
    DMachine& _m
)
{
    DState& s = self(_m);

    // anything is next
    if (s.m_off < s.m_len)
    {
        s.m_off += 1;
        s.m_ip  += 1;

        return;
    }

    fail(_m);

    return;
}

// op_choice
//   voperator: push a backtrack point (cursor + depths) and fall through.
void op_choice(
    DMachine& _m
)
{
    DState& s = self(_m);

    s.m_back.push_back(DState::DBt{ s.m_cur->m_arg,
                                    s.m_off,
                                    s.m_calls.size(),
                                    s.m_marks.size(),
                                    s.m_caps.size() });
    s.m_ip += 1;

    // a counted run's deepest backtrack stack
    if (s.m_count != nullptr)
    {
        raise(s.m_count->m_out->m_peak_back,
              s.m_back.size());
    }

    return;
}

// op_jump
//   voperator: unconditional transfer of control.
void op_jump(
    DMachine& _m
)
{
    DState& s = self(_m);

    s.m_ip = s.m_cur->m_arg;

    return;
}

// op_call
//   voperator: push the return address and enter a sub-rule.
void op_call(
    DMachine& _m
)
{
    DState& s = self(_m);

    s.m_calls.push_back(s.m_ip + 1);

    // a counted call is open until it returns or is unwound
    if (s.m_count != nullptr)
    {
        count_call(*s.m_count,
                   s.m_cur->m_arg,
                   s.m_off,
                   false);
        raise(s.m_count->m_out->m_peak_calls,
              s.m_calls.size());
    }

    s.m_ip = s.m_cur->m_arg;

    return;
}

// op_return
//   voperator: pop the return address and resume the caller. The return of
// the call a MEMO made keeps its rule's success.
void op_return(
    DMachine& _m
)
{
    DState& s = self(_m);

    // the call a MEMO made, returning
    if ( (!s.m_memo_open.empty()) &&
         ((s.m_memo_open.back().m_depth + 1u) == s.m_calls.size()) )
    {
        keep_success(s);
    }

    // a counted call closes
    if (s.m_count != nullptr)
    {
        close_calls(*s.m_count,
                    s.m_calls.size() - 1u);
    }

    s.m_ip = s.m_calls.back();
    s.m_calls.pop_back();

    return;
}

// op_commit
//   voperator: discard the most recent backtrack point and jump.
void op_commit(
    DMachine& _m
)
{
    DState& s = self(_m);

    s.m_back.pop_back();
    s.m_ip = s.m_cur->m_arg;

    return;
}

// op_fail
//   voperator: force the failure convention.
void op_fail(
    DMachine& _m
)
{
    fail(_m);

    return;
}

// op_match
//   voperator: accept - halt the machine successfully.
void op_match(
    DMachine& _m
)
{
    _m.m_ok     = true;
    _m.m_halted = true;

    return;
}

// op_set_class
//   voperator: match the current char against the class set; advance or fail.
void op_set_class(
    DMachine& _m
)
{
    DState& s = self(_m);

    // a member of the class is next
    if ( (s.m_off < s.m_len) &&
         (s.m_cur->m_set.find(s.m_data[s.m_off]) != std::string::npos) )
    {
        s.m_off += 1;
        s.m_ip  += 1;

        return;
    }

    fail(_m);

    return;
}

// op_mark
//   voperator: record the cursor as the start of a capture.
void op_mark(
    DMachine& _m
)
{
    DState& s = self(_m);

    s.m_marks.push_back(s.m_off);
    s.m_ip += 1;

    // a counted run's deepest mark stack
    if (s.m_count != nullptr)
    {
        raise(s.m_count->m_out->m_peak_marks,
              s.m_marks.size());
    }

    return;
}

// op_cap
//   voperator: pop the mark and record a tagged span [mark, cursor).
void op_cap(
    DMachine& _m
)
{
    DState&   s     = self(_m);
    const int start = s.m_marks.back();

    s.m_marks.pop_back();
    s.m_caps.push_back(DCapture{ s.m_cur->m_arg,
                                 start,
                                 s.m_off });
    s.m_ip += 1;

    // a counted run's most captures
    if (s.m_count != nullptr)
    {
        raise(s.m_count->m_out->m_peak_caps,
              s.m_caps.size());
    }

    return;
}

// op_memo
//   voperator: a CALL through the memo. A result kept for the rule at this
// position is replayed - its captures appended and the cursor moved to its
// end, or its failure taken - and the rule does not run; otherwise the rule
// is entered as CALL enters it, its result pending until it returns or a
// backtrack unwinds it.
void op_memo(
    DMachine& _m
)
{
    DState&            s     = self(_m);
    const DKept* const found = find_kept(s.m_memo,
                                         s.m_cur->m_arg,
                                         s.m_off);

    // kept before: replayed, and the rule not run
    if (found != nullptr)
    {
        // a copy: a failure below keeps others, and may move this one
        const DKept result = *found;

        s.m_memo_hits++;

        // a counted call, the memo's answer
        if (s.m_count != nullptr)
        {
            count_call(*s.m_count,
                       s.m_cur->m_arg,
                       s.m_off,
                       true);
        }

        // the rule failed here
        if (result.m_end == FAILED)
        {
            fail(_m);

            return;
        }

        const std::ptrdiff_t first =
            static_cast<std::ptrdiff_t>(result.m_from);
        const std::ptrdiff_t past  =
            first + static_cast<std::ptrdiff_t>(result.m_count);

        // the captures the rule made, if it made any
        if (result.m_count != 0u)
        {
            s.m_caps.insert(s.m_caps.end(),
                            s.m_memo_caps.begin() + first,
                            s.m_memo_caps.begin() + past);

            // a counted run's most captures
            if (s.m_count != nullptr)
            {
                raise(s.m_count->m_out->m_peak_caps,
                      s.m_caps.size());
            }
        }

        s.m_off = result.m_end;
        s.m_ip += 1;

        return;
    }

    s.m_memo_misses++;
    s.m_memo_open.push_back(DPending{ s.m_cur->m_arg,
                                      s.m_off,
                                      s.m_calls.size(),
                                      s.m_caps.size() });

    s.m_calls.push_back(s.m_ip + 1);

    // a counted call is open until it returns or is unwound
    if (s.m_count != nullptr)
    {
        count_call(*s.m_count,
                   s.m_cur->m_arg,
                   s.m_off,
                   false);
        raise(s.m_count->m_out->m_peak_calls,
              s.m_calls.size());
    }

    s.m_ip = s.m_cur->m_arg;

    return;
}

// op_name
//   display mnemonic for an opcode.
const char* op_name(
    int _op
)
{
    switch (_op)
    {
        case CHAR:   return "CHAR";
        case ANY:    return "ANY";
        case CHOICE: return "CHOICE";
        case JUMP:   return "JUMP";
        case CALL:   return "CALL";
        case RETURN: return "RETURN";
        case COMMIT: return "COMMIT";
        case FAIL:   return "FAIL";
        case MATCH:  return "MATCH";
        case SET:    return "SET";
        case MARK:   return "MARK";
        case CAP:    return "CAP";
        case MEMO:   return "MEMO";
        default:     break;
    }

    return "?";
}

// has_addr
//   whether an opcode carries a jump/address operand.
bool has_addr(
    int _op
)
{
    return ( (_op == CHOICE)  ||
             (_op == JUMP)    ||
             (_op == CALL)    ||
             (_op == COMMIT)  ||
             (_op == MEMO) );
}

// describe
//   one trace line for the instruction about to run (format in peg.hpp).
std::string describe(
    const DState& _s,
    const DInstr& _ins
)
{
    return "ip="     + std::to_string(_s.m_ip)           +
           " off="   + std::to_string(_s.m_off)          +
           " calls=" + std::to_string(_s.m_calls.size()) +
           " back="  + std::to_string(_s.m_back.size())  +
           " marks=" + std::to_string(_s.m_marks.size()) +
           " caps="  + std::to_string(_s.m_caps.size())  +
           " | "     + fmt(_ins);
}

/**
 * @brief Makes ready to count a run's profile.
 *
 * @param[out] _counter    the counter, made for this run.
 * @param[out] _out        the profile, emptied, with a rule for each of the
 *                         program's.
 * @param[in]  _prog       the program.
 * @param[in]  _positions  how many positions the input has: its length and
 *                         one.
 */
void start_counting(
    DCounter&       _counter,
    DProfile&       _out,
    const DProgram& _prog,
    std::size_t     _positions
)
{
    const DLayout     where = layout_of(_prog);
    const std::size_t rules = where.m_starts.size();

    _out = DProfile();
    _out.m_rules.resize(rules);
    _out.m_revisits_at.assign(_positions,
                              0u);

    // each rule named by its first address
    for (std::size_t index = 0u; index < rules; index++)
    {
        _out.m_rules[index].m_start = where.m_starts[index];
    }

    _counter.m_out       = &_out;
    _counter.m_owner     = where.m_owner;
    _counter.m_positions = _positions;
    _counter.m_stepped.assign(rules,
                              std::vector<re_std::uint64_t>());
    _counter.m_called.assign(rules,
                             std::vector<re_std::uint64_t>());
    _counter.m_touched_by.assign(rules,
                                 0u);
    _counter.m_arrivals_at.assign(_positions,
                                  0u);
    _counter.m_touched_at.assign(_positions,
                                 0u);

    return;
}

/**
 * @brief Counts the step about to run: the run's, its rule's, and an
 *        arrival where its cell is not the last step's.
 *
 * @param[in,out] _counter  the profile being counted.
 * @param[in]     _s        the run's state; its ip and cursor are the
 *                          step's.
 */
void count_step(
    DCounter&     _counter,
    const DState& _s
)
{
    DProfile& out  = *_counter.m_out;
    const int rule = rule_at(_counter,
                             _s.m_ip);

    out.m_steps++;

    // the gate's steps are no rule's, and end any stay in a cell
    if (rule < 0)
    {
        out.m_gate_steps++;
        _counter.m_last_rule = -1;

        return;
    }

    const std::size_t index = static_cast<std::size_t>(rule);
    const std::size_t at    = static_cast<std::size_t>(_s.m_off);

    out.m_rules[index].m_steps++;

    // a cell other than the last step's is an arrival
    if ( (rule != _counter.m_last_rule) ||
         (_s.m_off != _counter.m_last_off) )
    {
        out.m_rules[index].m_arrivals++;
        _counter.m_arrivals_at[at]++;

        // the first arrival at a cell touches it
        if (!test_and_set(_counter.m_stepped[index],
                          at,
                          _counter.m_positions))
        {
            _counter.m_touched_by[index]++;
            _counter.m_touched_at[at]++;
        }
    }

    _counter.m_last_rule = rule;
    _counter.m_last_off  = _s.m_off;

    return;
}

/**
 * @brief Ends a run's counts: the calls still open close, and the revisits
 *        and the memo's counts are filled in.
 *
 * @param[in,out] _counter  the profile being counted.
 * @param[in]     _s        the run's state, as the run left it.
 */
void finish_counting(
    DCounter&     _counter,
    const DState& _s
)
{
    DProfile& out = *_counter.m_out;

    // a call still open when the run stopped ran to its end
    close_calls(_counter,
                0u);

    // a rule's revisits are its arrivals at cells it had arrived at before
    for (std::size_t index = 0u; index < out.m_rules.size(); index++)
    {
        out.m_rules[index].m_revisits = out.m_rules[index].m_arrivals -
                                    _counter.m_touched_by[index];
        out.m_touched              += _counter.m_touched_by[index];
        out.m_revisits             += out.m_rules[index].m_revisits;
    }

    // and a position's, its arrivals at cells arrived at before
    for (std::size_t at = 0u; at < _counter.m_positions; at++)
    {
        out.m_revisits_at[at] = _counter.m_arrivals_at[at] -
                              _counter.m_touched_at[at];
    }

    out.m_memo_entries = _s.m_memo.m_used;
    out.m_memo_hits    = _s.m_memo_hits;
    out.m_memo_misses  = _s.m_memo_misses;

    return;
}

}  // anonymous namespace

/*
fmt
  One mnemonic, and the operand its kind carries: a literal quoted, a class
bracketed, a capture's tag after `#`, an address bare.
*/
std::string fmt(
    const DInstr& _ins
)
{
    std::string s = op_name(_ins.m_op);

    // the operand, as each kind carries it
    if (_ins.m_op == CHAR)
    {
        s += " '";
        s += _ins.m_ch;
        s += "'";
    }
    else if (_ins.m_op == SET)
    {
        s += " [" + _ins.m_set + "]";
    }
    else if (_ins.m_op == CAP)
    {
        s += " #" + std::to_string(_ins.m_arg);
    }
    else if (has_addr(_ins.m_op))
    {
        s += " " + std::to_string(_ins.m_arg);
    }

    return s;
}

/*
make_ops
  Every opcode of the family, MEMO among them, registered here and nowhere
else (invariant 1).
*/
DOpSet make_ops()
{
    DOpSet ops;

    ops.def(CHAR,
            "CHAR",
            &op_char);
    ops.def(ANY,
            "ANY",
            &op_any);
    ops.def(CHOICE,
            "CHOICE",
            &op_choice);
    ops.def(JUMP,
            "JUMP",
            &op_jump);
    ops.def(CALL,
            "CALL",
            &op_call);
    ops.def(RETURN,
            "RETURN",
            &op_return);
    ops.def(COMMIT,
            "COMMIT",
            &op_commit);
    ops.def(FAIL,
            "FAIL",
            &op_fail);
    ops.def(MATCH,
            "MATCH",
            &op_match);
    ops.def(SET,
            "SET",
            &op_set_class);
    ops.def(MARK,
            "MARK",
            &op_mark);
    ops.def(CAP,
            "CAP",
            &op_cap);
    ops.def(MEMO,
            "MEMO",
            &op_memo);

    return ops;
}

/*
run
  The rebased driver on a default machine.  Parses a parse_state<char> from
its offset; on success advances offset to the match end and hands back
captures, on failure leaves offset unchanged (match-or-restore).
*/
bool run(
    DParseState<char>&     _state,
    const DProgram&        _prog,
    const DOpSet&          _ops,
    std::vector<DCapture>* _caps
)
{
    DMachine m;

    return run(m,
               _state,
               _prog,
               _ops,
               _caps);
}

/*
run
  On the caller's machine: the driver with a capture sink and no profile.
*/
bool run(
    DMachine&              _machine,
    DParseState<char>&     _state,
    const DProgram&        _prog,
    const DOpSet&          _ops,
    std::vector<DCapture>* _caps
)
{
    DSinks out;

    out.m_captures = _caps;

    return run(_machine,
               _state,
               _prog,
               _ops,
               out);
}

namespace
{

/**
 * @brief Runs one step of a program: the instruction at the ip, traced and
 *        counted as asked, dispatched to its operator.
 *
 * @param[in,out] _machine  the machine.
 * @param[in,out] _s        the run's state.
 * @param[in]     _prog     the program.
 * @param[in]     _ops      the operators.
 * @return true while the machine runs on; false when the step limit, an ip
 *         with no instruction, an opcode with no operator, a MATCH or a
 *         failure with nowhere to go back to stopped it.
 */
bool step(
    DMachine&       _machine,
    DState&         _s,
    const DProgram& _prog,
    const DOpSet&   _ops
)
{
    // the step limit stops the machine, the run unfinished
    if (_machine.m_steps >= _machine.m_step_limit)
    {
        _machine.m_ok    = false;
        _machine.m_error = "step limit";

        return false;
    }

    // an ip with no instruction - the first of an empty program, which
    // ebnf::compile returns for a grammar it cannot parse - is an
    // ordinary failure, not a read past the end of the program
    if ( (_s.m_ip < 0) ||
         (static_cast<std::size_t>(_s.m_ip) >= _prog.size()) )
    {
        _machine.m_ok    = false;
        _machine.m_error = _prog.empty() ? "empty program"
                                         : "ip out of range";

        return false;
    }

    const DInstr& ins = _prog[static_cast<std::size_t>(_s.m_ip)];

    _s.m_cur = &ins;

    // a line a dispatch, before the operator runs
    if (_machine.m_trace != nullptr)
    {
        _machine.m_trace->push_back(describe(_s,
                                             ins));
    }

    // and a count, as the line would have it
    if (_s.m_count != nullptr)
    {
        count_step(*_s.m_count,
                   _s);
    }

    const DVoperator* h = _ops.find(ins.m_op);

    // an opcode the operators do not have stops the machine
    if (h == nullptr)
    {
        _machine.m_halted = true;
        _machine.m_error  = "no operator for opcode " +
                          std::to_string(ins.m_op);

        return false;
    }

    (*h)(_machine);

    // a MATCH, or a failure with nowhere to go back to
    return !_machine.m_halted;
}

}  // anonymous namespace

/*
run
  Over sinks: the driver loop. The machine is the caller's, so its step limit
and trace sink apply; the family state is local and is detached from the
machine again before returning. A profile is counted around each dispatch, as
the trace is written: the step before the operator runs, at the cursor it runs
at, and the stacks' sizes after.
*/
bool run(
    DMachine&          _machine,
    DParseState<char>& _state,
    const DProgram&    _prog,
    const DOpSet&      _ops,
    const DSinks&      _sinks
)
{
    DState   s;
    DCounter counted;

    s.m_prog      = &_prog;
    s.m_data      = _state.m_data;
    s.m_len       = static_cast<int>(_state.m_length);
    s.m_off       = static_cast<int>(_state.m_offset);
    s.m_positions = (std::max)(_state.m_length,
                               _state.m_offset) + 1u;

    // a profile counts from the first step, at every position the cursor
    // can stand at
    if (_sinks.m_counts != nullptr)
    {
        start_counting(counted,
                       *_sinks.m_counts,
                       _prog,
                       s.m_positions);
        s.m_count = &counted;
    }

    _machine.m_ext    = &s;
    _machine.m_steps  = 0;
    _machine.m_halted = false;
    _machine.m_ok     = false;
    _machine.m_error.clear();

    // each step, until the machine stops
    while (step(_machine,
                s,
                _prog,
                _ops))
    {
        _machine.m_steps += 1;
    }

    _machine.m_ext = nullptr;

    // the profile is the run's, whatever its outcome
    if (s.m_count != nullptr)
    {
        finish_counting(*s.m_count,
                        s);
    }

    // match-or-restore: advance + publish captures on success, else no change
    if (_machine.m_ok)
    {
        _state.m_offset = static_cast<std::size_t>(s.m_off);

        // the captures, where they were asked for
        if (_sinks.m_captures != nullptr)
        {
            *_sinks.m_captures = s.m_caps;
        }
    }

    return _machine.m_ok;
}

/*
layout_of
  The same reading of a program the workbench labels its rules by: after the
gate, a rule ends at each RETURN. A program it does not fit - one whose call
lands inside such a span - is read by where its calls land instead, which is
every rule a run can enter.
*/
DLayout layout_of(
    const DProgram& _prog
)
{
    DLayout     out;
    std::size_t at = 0u;

    // the gate ends one past the first MATCH
    while ( (at < _prog.size()) &&
            (_prog[at].m_op != MATCH) )
    {
        at++;
    }

    const std::size_t gate = at + 1u;

    // a rule a RETURN, each starting where the one before ended
    for (at = gate; at < _prog.size(); )
    {
        out.m_starts.push_back(static_cast<int>(at));

        // to the rule's RETURN
        while ( (at < _prog.size()) &&
                (_prog[at].m_op != RETURN) )
        {
            at++;
        }

        at++;
    }

    std::vector<int> targets;

    out.m_regular = true;

    // every call must land on a rule's start
    for (const DInstr& each : _prog)
    {
        // a call, and where it lands
        if ( (each.m_op == CALL) ||
             (each.m_op == MEMO) )
        {
            targets.push_back(each.m_arg);

            // inside a rule, or outside them all
            if (!std::binary_search(out.m_starts.begin(),
                                    out.m_starts.end(),
                                    each.m_arg))
            {
                out.m_regular = false;
            }
        }
    }

    // a program that is not laid out so has its rules where its calls land
    if (!out.m_regular)
    {
        std::sort(targets.begin(),
                  targets.end());
        targets.erase(std::unique(targets.begin(),
                                  targets.end()),
                      targets.end());
        out.m_starts.clear();

        // each place a call lands
        for (const int target : targets)
        {
            // a call into the gate, or past the program, starts no rule
            if ( (target >= static_cast<int>(gate)) &&
                 (static_cast<std::size_t>(target) < _prog.size()) )
            {
                out.m_starts.push_back(target);
            }
        }
    }

    std::size_t next = 0u;

    out.m_owner.assign(_prog.size(),
                       -1);

    // each address is the last rule to start at or before it
    for (at = 0u; at < _prog.size(); at++)
    {
        // the rules that have started by this address
        while ( (next < out.m_starts.size()) &&
                (static_cast<std::size_t>(out.m_starts[next]) <= at) )
        {
            next++;
        }

        out.m_owner[at] = static_cast<int>(next) - 1;
    }

    return out;
}

/*
memoized
  An opcode for an opcode: MEMO takes CALL's operand and its place, so the
rewrite moves no address and needs no relocation.
*/
DProgram memoized(
    const DProgram&         _prog,
    const std::vector<int>& _starts
)
{
    std::vector<int> chosen = _starts;
    DProgram         out    = _prog;

    std::sort(chosen.begin(),
              chosen.end());

    // every instruction, for the calls among them
    for (DInstr& each : out)
    {
        // a call to a chosen rule goes through the memo
        if ( (each.m_op == CALL) &&
             (std::binary_search(chosen.begin(),
                                 chosen.end(),
                                 each.m_arg)) )
        {
            each.m_op = MEMO;
        }
    }

    return out;
}

/*
worth_memoizing
  A rule's repeated calls ran steps a memo would not have run; every call of
it, repeated or not, pays to keep its result or look it up. The rule is worth
it when the first is the greater. Each rule is judged by its own repeats, so
a rule whose repeats run inside another chosen rule's may be chosen with it;
the memo answering the outer leaves the inner fewer calls, never more.
*/
std::vector<int> worth_memoizing(
    const DProfile& _profile
)
{
    std::vector<int> out;

    // a rule at a time, in layout order
    for (const DProfile::DRuleCounts& each : _profile.m_rules)
    {
        // repeats that ran more than the memo would cost every call
        if ( (each.m_repeats > 0u) &&
             (each.m_repeat_steps > (MEMO_COST * each.m_calls)) )
        {
            out.push_back(each.m_start);
        }
    }

    return out;
}

/*
accumulate
  Counts add; peaks do not, since two runs' stacks are never on the machine
at once. The memo's size is a peak in the same way: each run has its own.
*/
void accumulate(
    DProfile&       _total,
    const DProfile& _run
)
{
    // an empty total takes the run's rules
    if (_total.m_rules.empty())
    {
        _total.m_rules.resize(_run.m_rules.size());

        // each named by its first address
        for (std::size_t index = 0u; index < _run.m_rules.size(); index++)
        {
            _total.m_rules[index].m_start = _run.m_rules[index].m_start;
        }
    }

    const std::size_t rules = (std::min)(_total.m_rules.size(),
                                         _run.m_rules.size());

    // rule by rule
    for (std::size_t index = 0u; index < rules; index++)
    {
        DProfile::DRuleCounts&       into = _total.m_rules[index];
        const DProfile::DRuleCounts& from = _run.m_rules[index];

        into.m_steps        += from.m_steps;
        into.m_arrivals     += from.m_arrivals;
        into.m_revisits     += from.m_revisits;
        into.m_calls        += from.m_calls;
        into.m_repeats      += from.m_repeats;
        into.m_repeat_steps += from.m_repeat_steps;
        into.m_hits         += from.m_hits;
    }

    // as many positions as the longer input has
    if (_total.m_revisits_at.size() < _run.m_revisits_at.size())
    {
        _total.m_revisits_at.resize(_run.m_revisits_at.size(),
                                    0u);
    }

    // position by position
    for (std::size_t at = 0u; at < _run.m_revisits_at.size(); at++)
    {
        _total.m_revisits_at[at] += _run.m_revisits_at[at];
    }

    _total.m_steps        += _run.m_steps;
    _total.m_gate_steps   += _run.m_gate_steps;
    _total.m_touched      += _run.m_touched;
    _total.m_revisits     += _run.m_revisits;
    _total.m_memo_hits    += _run.m_memo_hits;
    _total.m_memo_misses  += _run.m_memo_misses;
    _total.m_memo_entries  = (std::max)(_total.m_memo_entries,
                                        _run.m_memo_entries);
    _total.m_peak_calls    = (std::max)(_total.m_peak_calls,
                                        _run.m_peak_calls);
    _total.m_peak_back     = (std::max)(_total.m_peak_back,
                                        _run.m_peak_back);
    _total.m_peak_marks    = (std::max)(_total.m_peak_marks,
                                        _run.m_peak_marks);
    _total.m_peak_caps     = (std::max)(_total.m_peak_caps,
                                        _run.m_peak_caps);

    return;
}

}  // namespace peg

NS_END  // vparse
NS_END  // parsegen
NS_END  // djinterp


#endif  // floor, for now
