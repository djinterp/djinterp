/*******************************************************************************
* djinterp [cpp][container]                                   min_stack_desc.hpp
*
*   A min_stack you talk to, in C++: DMinStackDesc, which owns the stack of
* exact numbers min_stack_desc.h speaks for, and gives its receiver.
*
*   The receiver is C's, the one d_min_stack_desc_receiver gives: a C++
* session offers readings to it as to any receiver, so what it does and says is
* the C binding's exactly. Its words are loaded into the session when the stack
* is made, and the session must outlive the stack.
*
* HOW TO USE
* ----------
*   DSession session(english()); DMinStackDesc stack(session);
* session.run("push 5. what is on top?", stack.receiver(), DStyle(), lines).
* stack.count() is how many numbers it holds; session.say(stack.describe())
* describes it.
*
* OPTIONS
* -------
*   None.
*
* CONFIGURATION
* -------------
*   None of its own. C++98 or later; it moves from C++11 and copies at no
* level. Link min_stack_desc.c, min_stack.c and linked_node.c with desc's C
* units.
*
*
* path:      /inc/djinterp/cpp/container/stack/min_stack_desc.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.11
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE STACK
    ---------
    1.  DMinStackDesc
*/

#ifndef DJINTERP_CONTAINER_STACK_MIN_STACK_DESC_HPP
#define DJINTERP_CONTAINER_STACK_MIN_STACK_DESC_HPP 1

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
// djinterp
#include "../../desc/desc_session.hpp"                     // DSessionView
#include "../../../c/container/stack/min_stack_desc.h"     // the C binding
#include "./min_stack_desc_grammar.hpp"                   // en::stack::*


NS_DJINTERP
NS_DESC


//==============================================================================
// 1.  THE STACK
//==============================================================================

// 1.1    DMinStackDesc
//------------------------------------------------------------------------------
// DMinStackDesc
//   class: a stack of numbers and the receiver that speaks for it. One that
// could not be made (its words did not load, or no memory) is not open; its
// receiver then accepts nothing (an offer to it is a bad argument).
class DMinStackDesc : public DObject
{
    D_DESC_OBJECT(DMinStackDesc, DObject)

public:
    explicit DMinStackDesc(
        DSessionView& _session
    ) D_NOEXCEPT
        : DObject(),
          m_stack(::d_min_stack_desc_new(_session.core())),
          m_session(_session.core())
    {}

    ~DMinStackDesc()
    {
        ::d_min_stack_desc_free(m_stack);
    }

#if (D_MOVE_ENABLED == 1)
    DMinStackDesc(
        DMinStackDesc&& _other
    ) D_NOEXCEPT
        : DObject(),
          m_stack(_other.m_stack),
          m_session(_other.m_session)
    {
        _other.m_stack = D_NULLPTR;
    }

    DMinStackDesc&
    operator=(
        DMinStackDesc&& _other
    ) D_NOEXCEPT
    {
        if (this != &_other)
        {
            ::d_min_stack_desc_free(m_stack);
            m_stack        = _other.m_stack;
            m_session      = _other.m_session;
            _other.m_stack = D_NULLPTR;
        }

        return *this;
    }

    explicit operator bool() const D_NOEXCEPT
    {
        return is_open();
    }

#endif  // D_MOVE_ENABLED

    bool is_open() const D_NOEXCEPT
    {
        return (m_stack != D_NULLPTR);
    }

    // receiver
    //   function: the receiver to offer readings to; one that accepts
    // nothing when the stack is not open.
    const ::dj_desc_receiver&
    receiver() const D_NOEXCEPT
    {
        static const ::dj_desc_receiver NONE =
            D_DESC_RECEIVER_INIT("stack",
                                 D_NULLPTR,
                                 D_NULLPTR,
                                 "container.stack");
        const ::dj_desc_receiver* got =
            ::d_min_stack_desc_receiver(m_stack);

        return (got != D_NULLPTR) ? *got : NONE;
    }

    // count, describe
    //   functions: how many numbers it holds; and the stack described, as a
    // term to say, which lasts until the session's next reading.
    std::size_t
    count() const D_NOEXCEPT
    {
        return ::d_min_stack_desc_count(m_stack);
    }

    // name
    //   function: what the stack is called ("call the stack todo"), "" while
    // it has no name.
    std::string
    name() const
    {
        return std::string(::d_min_stack_desc_name(m_stack));
    }

    std::string
    summary() const D_OVERRIDE
    {
        return std::string(class_name()) + " " +
               ( name().empty() ? std::string("(unnamed)") : name() );
    }

    DTerm
    describe() D_NOEXCEPT
    {
        return DTerm(m_session,
                     ::d_min_stack_desc_describe(m_stack));
    }

    // stack, core
    //   functions: the min_stack itself, its values each a
    // dj_desc_number; and the C binding.
    ::dj_min_stack*
    stack() D_NOEXCEPT
    {
        return ::d_min_stack_desc_stack(m_stack);
    }

    ::dj_min_stack_desc* core() D_NOEXCEPT
    {
        return m_stack;
    }

private:
    D_DELETED_FN(DMinStackDesc(const DMinStackDesc&))
    D_DELETED_FN(DMinStackDesc& operator=(const DMinStackDesc&))

    ::dj_min_stack_desc*   m_stack;
    const ::dj_desc*       m_session;
};


NS_END  // desc
NS_END  // djinterp


#endif  // DJINTERP_CONTAINER_STACK_MIN_STACK_DESC_HPP
