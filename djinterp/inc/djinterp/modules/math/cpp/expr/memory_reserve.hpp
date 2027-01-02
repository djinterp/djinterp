/*******************************************************************************
* djinterp [math]                                             memory_reserve.hpp
*
* Memory kept back, so that a work of the language's that runs out of it ends in
* an error and not with the program.
*   WHY. The language's terms, texts and tables are held in std's containers,
* and what one does where memory runs out is its own: it throws std::bad_alloc,
* which the calls for C catch, and in a build without exceptions the program
* ends. That is the default there, as it is for any container (S794). Where a
* program would rather go on, it keeps some memory back.
*   HOW. While an expr_memory_reserve lives, an allocation that fails on its
* thread gives up what it keeps, and is tried again: std's new-handler does
* that. What the language was doing then stops at its next step: a parse, a
* derivative, an antiderivative and an integral by the rules with the error
* no_memory; a simplification with the term as it is by then, which is worth the
* same; and a limit by the rules as one they do not know.
*   HOW MUCH. What a work asks for between one step and the next: a few
* thousand bytes, and a block as large as the largest vector it grows: a
* hundred bytes for each character of a text that is parsed, 330 for each part
* of a sum or a product that is simplified. 65536 bytes do for a term of a few
* hundred nodes. Where what is kept does not do, the work ends as it would have
* without.
*   WHAT IT CHANGES. The program's new-handler is this one from a reserve's
* making on. Where an allocation fails on a thread with nothing left to give up
* it puts back the handler there was, or none, which operator new asks next; and
* the next reserve sets it again.
*   STEPS. Chunk 114 made this header, for the owner's note of 2026.12.25 on
* S794.
*
* HOW TO USE
* ----------
*   Reached through expr.hpp:
*     m::expr_memory_reserve kept(65536);
*     const m::expr          f = m::parse(text).simplify();
*
*     if (kept.ran_out()) { }  // f may be an error, or not as simple as it is
* The calls for C (math/c/expr/expr.h) keep D_CFG_MATH_EXPR_MEMORY_RESERVE bytes
* each, in a build without exceptions, and give NO_MEMORY where they run out.
*
* OPTIONS
* -------
*   How many bytes, given to the constructor; 0 for none.
*
* CONFIGURATION
* -------------
*   D_CFG_MATH_EXPR_MEMORY_RESERVE (cfg_expr.h), 0 by default, is what the calls
* for C keep. Where the compiler has no thread-local storage, a reserve is asked
* for and given back at once: it says whether there was that much. It compiles
* from C++11, as the language does, and is empty below it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/math/cpp/expr/memory_reserve.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE RESERVE
    -----------
    1.  expr_memory_reserve
    2.  expr_no_memory
2.  WHAT IT IS MADE OF
    ------------------
    1.  A thread's reserves, and the handler there was
         1.  expr_memory_innermost
         2.  expr_memory_before
    2.  Its members
         1.  expr_memory_reserve
         2.  ran_out
             is_short
         3.  give
*/

#ifndef DJINTERP_MATH_EXPR_MEMORY_RESERVE_HPP
#define DJINTERP_MATH_EXPR_MEMORY_RESERVE_HPP 1

// djinterp
#include "../../../../cpp/djinterp.hpp"      // framework root
#include "../../config/cpp/expr/cfg_expr.h"  // D_MATH_EXPR_FN

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <atomic>   // std::atomic
#include <cstddef>  // std::size_t
#include <new>      // std::new_handler, std::nothrow
// djinterp
#include "../../../../env/c/env_vendor_attributes.h"  // D_THREAD_LOCAL
#include "../math_common.hpp"                         // NS_MATH
#include "./expr_common.hpp"                          // expr_error


NS_DJINTERP
NS_MATH


//==============================================================================
// 1.  THE RESERVE
//==============================================================================

// 1.1
// expr_memory_reserve
//   class: some memory kept back for as long as it lives, for the thread that
// made it: an allocation that fails there gives it up and is tried again, and
// what the language is doing stops at its next step (the banner's). Reserves
// nest, the innermost given up first; each is destroyed by its own thread, and
// before any made earlier there.
class expr_memory_reserve
{
public:
    /**
     * @brief Keeps _bytes of memory back.
     *
     * @param[in] _bytes  how many; 0 for none: the reserve then does nothing.
     *
     * Where there are not that many, ran_out says so at once.
     */
    explicit expr_memory_reserve(
        std::size_t _bytes
    );

    ~expr_memory_reserve();

    /**
     * @brief Whether memory ran out on this thread since the reserve was made,
     *        or there was not enough to keep back.
     *
     * @return `true` if it did.
     */
    D_NODISCARD bool
    ran_out() const D_NOEXCEPT;

    /**
     * @brief Whether this thread's innermost reserve has run out.
     *
     * @return ran_out(), of that one; `false` where the thread has none.
     */
    D_NODISCARD static bool
    is_short() D_NOEXCEPT;

private:
    // one block, given up once: no copy, no assignment
    expr_memory_reserve(const expr_memory_reserve&) = delete;
    expr_memory_reserve& operator=(const expr_memory_reserve&) = delete;

    // give
    //   the new-handler: the innermost block this thread has, given up.
    static void
    give();

    void*                m_block;
    expr_memory_reserve* m_outer;
    bool                 m_ran_out;
};

// 1.2
// expr_no_memory
//   function: the error of a step that stops where memory ran out.
NS_INTERNAL

    inline expr_error
    expr_no_memory()
    {
        return expr_error(expr_status::no_memory,
                          expr_no_offset,
                          "memory ran out");
    }

NS_END  // internal

#if D_INTERNAL_MATH_EXPR_DEFINED


//==============================================================================
// 2.  WHAT IT IS MADE OF
//==============================================================================

// 2.1    A thread's reserves, and the handler there was
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.1.1
    // expr_memory_innermost
    //   function: this thread's innermost reserve, null where it has none.
    D_MATH_EXPR_FN expr_memory_reserve*&
    expr_memory_innermost()
    {
#if D_THREAD_LOCAL_AVAILABLE
        static D_THREAD_LOCAL expr_memory_reserve* innermost = D_NULLPTR;
#else
        static expr_memory_reserve* innermost = D_NULLPTR;
#endif  // D_THREAD_LOCAL_AVAILABLE

        return innermost;
    }

    // 2.1.2
    // expr_memory_before
    //   function: the new-handler there was before the reserves', null where
    // there was none.
    D_MATH_EXPR_FN std::atomic<std::new_handler>&
    expr_memory_before()
    {
        static std::atomic<std::new_handler> before(D_NULLPTR);

        return before;
    }

NS_END  // internal

// 2.2    Its members
//------------------------------------------------------------------------------
// 2.2.1
// expr_memory_reserve, ~expr_memory_reserve
//   1.1's, defined: the block asked for first, by the handlers there are; then
// the handler set, where it is not, and the reserve this thread's innermost.
D_MATH_EXPR_FN
expr_memory_reserve::expr_memory_reserve(
    std::size_t _bytes
)
    : m_block( (_bytes > 0) ? ::operator new(_bytes, std::nothrow)
                            : D_NULLPTR ),
      m_outer(internal::expr_memory_innermost()),
      m_ran_out( (_bytes > 0) &&
                 (m_block == D_NULLPTR) )
{
#if D_THREAD_LOCAL_AVAILABLE
    // nothing kept: nothing to give up
    if (_bytes > 0)
    {
        const std::new_handler now = std::get_new_handler();

        // another's, or none: ours, which hands over to it
        if (now != &expr_memory_reserve::give)
        {
            internal::expr_memory_before().store(now);
            std::set_new_handler(&expr_memory_reserve::give);
        }

        internal::expr_memory_innermost() = this;
    }
#else
    // no thread's own: there was that much, or not
    ::operator delete(m_block);
    m_block = D_NULLPTR;
#endif  // D_THREAD_LOCAL_AVAILABLE
}

D_MATH_EXPR_FN
expr_memory_reserve::~expr_memory_reserve()
{
    // one that kept nothing is not in the chain
    if (internal::expr_memory_innermost() == this)
    {
        internal::expr_memory_innermost() = m_outer;
    }

    ::operator delete(m_block);
}

// 2.2.2
// ran_out, is_short
//   1.1's, defined.
D_NODISCARD D_MATH_EXPR_FN bool
expr_memory_reserve::ran_out() const D_NOEXCEPT
{
    return m_ran_out;
}

D_NODISCARD D_MATH_EXPR_FN bool
expr_memory_reserve::is_short() D_NOEXCEPT
{
    const expr_memory_reserve* const innermost =
        internal::expr_memory_innermost();

    return ( (innermost != D_NULLPTR) &&
             (innermost->m_ran_out) );
}

// 2.2.3
// give
//   1.1's, defined: each reserve from the innermost on has run out, up to the
// first that has its block, which is given up. With none that has, the handler
// there was is put back, or none: operator new asks again what there is.
D_MATH_EXPR_FN void
expr_memory_reserve::give()
{
    for (expr_memory_reserve* at = internal::expr_memory_innermost();
         at != D_NULLPTR;
         at = at->m_outer)
    {
        at->m_ran_out = true;

        if (at->m_block != D_NULLPTR)
        {
            ::operator delete(at->m_block);
            at->m_block = D_NULLPTR;

            return;
        }
    }

    std::set_new_handler(internal::expr_memory_before().exchange(D_NULLPTR));

    return;
}

#endif  // D_INTERNAL_MATH_EXPR_DEFINED

NS_END  // math
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_MATH_EXPR_MEMORY_RESERVE_HPP
