/*******************************************************************************
* djinterp [container]                                        min_stack_desc.hpp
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
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. C++98 or later; it moves from
* C++11 and copies at no level. Link min_stack_desc.c, min_stack.c and
* linked_node.c with desc's C units.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/container/stack/min_stack_desc.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.31
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE STACK
    ---------
    1.  The class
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
#include "./min_stack_desc_grammar.hpp"                    // en::stack::*


NS_DJINTERP
NS_DESC


//==============================================================================
// 1.  THE STACK
//==============================================================================

// 1.1    The class
//------------------------------------------------------------------------------
// 1.1.1
// DMinStackDesc
//   class: a stack of numbers and the receiver that speaks for it. One that
// could not be made (its words did not load, or no memory) is not open; its
// receiver then accepts nothing (an offer to it is a bad argument).
class DMinStackDesc : public DObject
{
    /**
     * @brief The class's DMeta (static_meta), and the object's (meta): what
     *        D_DESC_OBJECT declares.
     *
     * @return the DMeta.
     */
    D_DESC_OBJECT(DMinStackDesc,
                  DObject)

public:
    /**
     * @brief A stack of numbers whose receiver speaks in a session's language;
     *        not open when its words did not load, or there was no memory.
     *
     * @param[in,out] _session  the session it speaks in.
     */
    explicit
    DMinStackDesc(
        DSessionView& _session
    ) D_NOEXCEPT
        : DObject(),
          m_stack(::d_min_stack_desc_new(_session.core())),
          m_session(_session.core())
    {}

    /**
     * @brief Frees the stack and its binding (d_min_stack_desc_free).
     */
    ~DMinStackDesc()
    {
        ::d_min_stack_desc_free(m_stack);
    }

#if (D_MOVE_ENABLED == 1)
    /**
     * @brief Takes _other's stack; _other is left not open.
     *
     * @param[in,out] _other  the stack to take.
     */
    DMinStackDesc(
        DMinStackDesc&& _other
    ) D_NOEXCEPT
        : DObject(),
          m_stack(_other.m_stack),
          m_session(_other.m_session)
    {
        _other.m_stack = D_NULLPTR;
    }

    /**
     * @brief Frees this stack and takes _other's; _other is left not open.
     *
     * @param[in,out] _other  the stack to take.
     * @return *this.
     */
    DMinStackDesc& operator=(
        DMinStackDesc&& _other
    ) D_NOEXCEPT
    {
        // not itself: its stack freed, the other's taken
        if (this != &_other)
        {
            ::d_min_stack_desc_free(m_stack);
            m_stack        = _other.m_stack;
            m_session      = _other.m_session;
            _other.m_stack = D_NULLPTR;
        }

        return *this;
    }

    /**
     * @brief Whether the stack is open (is_open).
     *
     * @return true when it is open.
     */
    explicit operator bool() const D_NOEXCEPT
    {
        return is_open();
    }

#endif  // D_MOVE_ENABLED

    /**
     * @brief Whether the stack could be made.
     *
     * @return true when it is open.
     */
    bool is_open() const D_NOEXCEPT
    {
        return (m_stack != D_NULLPTR);
    }

    /**
     * @brief The receiver to offer readings to.
     *
     * @return the stack's receiver; one that accepts nothing when the stack is
     *         not open.
     */
    const ::dj_desc_receiver& receiver() const D_NOEXCEPT
    {
        static const ::dj_desc_receiver NONE =
            D_DESC_RECEIVER_INIT("stack",
                                 D_NULLPTR,
                                 D_NULLPTR,
                                 "container.stack");
        const ::dj_desc_receiver* got = ::d_min_stack_desc_receiver(m_stack);

        return (got != D_NULLPTR) ? *got : NONE;
    }

    /**
     * @brief How many numbers the stack holds.
     *
     * @return the count; 0 when it is not open.
     */
    std::size_t count() const D_NOEXCEPT
    {
        return ::d_min_stack_desc_count(m_stack);
    }

    /**
     * @brief What the stack is called ("call the stack todo").
     *
     * @return the name; "" while it has none.
     */
    std::string name() const
    {
        return std::string(::d_min_stack_desc_name(m_stack));
    }

    /**
     * @brief The stack in words: its class's name and its own.
     *
     * @return "DMinStackDesc todo"; "DMinStackDesc (unnamed)" while it has no
     *         name.
     */
    std::string summary() const D_OVERRIDE
    {
        return std::string(class_name()) + " " +
               ( name().empty() ? std::string("(unnamed)") : name() );
    }

    /**
     * @brief The stack described, as a term to say.
     *
     * @return the term, which lasts until the session's next reading; not valid
     *         when the stack is not open or the session's scratch is spent.
     */
    DTerm describe() D_NOEXCEPT
    {
        return DTerm(m_session,
                     ::d_min_stack_desc_describe(m_stack));
    }

    /**
     * @brief The min_stack itself, its values each a dj_desc_number.
     *
     * @return the stack; NULL when it is not open.
     */
    ::dj_min_stack* stack() D_NOEXCEPT
    {
        return ::d_min_stack_desc_stack(m_stack);
    }

    /**
     * @brief The C binding.
     *
     * @return the binding; NULL when the stack is not open.
     */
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
