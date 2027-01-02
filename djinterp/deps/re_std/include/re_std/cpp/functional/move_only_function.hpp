/*******************************************************************************
* re_std [functional]                                     move_only_function.hpp
*
* move_only_function class header:
*   move_only_function - an OWNING type-erased callable, holding a target that need not be copyable.
*
*   Move-only by design: the target need not be copyable, which is what lets a
wrapper hold a unique_ptr capture or a move-only lambda. std::function
cannot, because it requires CopyConstructible targets even when nothing ever
copies it - a requirement that rejects perfectly good callables.
*
*   THE SIGNATURE'S QUALIFIERS ARE PART OF THE TYPE, and honouring that is the
* whole reason this file has twelve specialisations rather than one.
* `move_only_function<void() const>` must be callable on a const wrapper and must invoke
* the target as const; `move_only_function<void() &&>` must only be callable on an rvalue
* wrapper and must invoke the target as an rvalue.  A single specialisation
* that ignored the qualifiers would silently let a const wrapper call a
* non-const target - which is exactly the const-correctness hole
* std::function has and that these types were introduced to close.
*
*   EMPTY IS `m_ops == 0`, and nothing else.  There is no separate flag and no
* engaged bit: a default-constructed or moved-from wrapper has a null
* operations pointer, operator bool tests it, and calling through it is
* undefined exactly as std specifies.
*
*   INVOKING A MOVED-FROM WRAPPER IS UNDEFINED, not empty-checked.  std makes
* the same choice; a branch on every call to catch a bug the caller already
* has would be paid by every correct program.
*
*   STD IS C++23; re_std IS C++11 (noexcept signature forms C++17).
*   `R(Args...) noexcept` only became a distinct TYPE in C++17, so those six
* specialisations cannot exist below it - not a re_std limitation but a
* language one.  Everything else needs only variadic templates and
* ref-qualified member functions, both C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::move_only_function and re_std::Target, part
* of re_std's <functional>; it needs C++11 or later.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++11 <--> C++26
* path:      /include/re_std/cpp/functional/move_only_function.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_MOVE_ONLY_FUNCTION_HPP
#define RE_STD_FUNCTIONAL_MOVE_ONLY_FUNCTION_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"  // enable_if, is_same, decay
#include "../utility/utility.hpp"          // operator
#include "./invoke.hpp"                    // invoke
#include "./func_storage.hpp"              // func_buffer, func_ops,
                                           // func_manager, func_ops_holder


namespace re_std
{

// move_only_function
//   class: primary template, deliberately undefined - only function-type
// specialisations are valid, so a non-signature argument is a clear error.
template<typename Signature>
class move_only_function;

// move_only_function<Result(Args...)>
//   class: target invoked as the target&.
template<typename Result,
         typename... Args>
class move_only_function<Result(Args...)>
{
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Result (*invoker_type)(internal::func_buffer&, Args&&...);

    internal::func_buffer     m_buffer;
    const internal::func_ops* m_ops;
    invoker_type              m_invoke;

    /**
     * @brief Calls the Target in _buffer as an lvalue, through invoke: the call
     *        operator's erased step.
     *
     * @param[in,out] _buffer  the storage.
     * @param[in]     _args    the arguments, forwarded.
     * @return the result, as Result.
     */
    template<typename Target>
    static
    Result m_invoke_target(
        internal::func_buffer& _buffer,
        Args&&...              _args
    )
    {
        return static_cast<Result>(re_std::invoke(
            static_cast<Target&>(internal::func_manager<Target>::get(_buffer)),
            static_cast<Args&&>(_args)...));
    }

public:
    // result_type
    //   type: the return type of the signature.
    typedef Result result_type;

    /**
     * @brief Makes an empty move_only_function<Result(Args...)>.
     */
    move_only_function() RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    /**
     * @brief Makes an empty move_only_function<Result(Args...)> from nullptr.
     */
    move_only_function(
        decltype(nullptr)
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    /**
     * @brief Wraps a decayed copy of _func, in the inline buffer when it fits,
     *        else on the heap; it is called as an lvalue.
     *
     * @note    Not for a move_only_function itself.
     * @note    A null function pointer is wrapped as it is, so the wrapper is
     *          not empty; std makes it empty.
     *
     * @param[in] _func  the callable, forwarded.
     */
    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, move_only_function>::value,
                 int>::type = 0>
    move_only_function(
        Func&& _func
    )
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {
        typedef typename decay<Func>::type Target;
        internal::func_manager<Target>::construct(
            m_buffer, static_cast<Func&&>(_func));
        m_ops    = &internal::func_ops_holder<Target, false>::value;
        m_invoke = &m_invoke_target<Target>;

        return;
    }

    /**
     * @brief Moves the target out of _other.
     *
     * @param[in] _other  the wrapper to move from.
     * @post   _other is empty.
     */
    move_only_function(
        move_only_function&& _other
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(_other.m_ops),
          m_invoke(_other.m_invoke)
    {
        if (m_ops)
        {
            m_ops->m_move(m_buffer,
                          _other.m_buffer);
        }

        _other.m_ops    = 0;
        _other.m_invoke = 0;

        return;
    }

    /**
     * @brief Move-assigns: its target goes, then _other's comes.
     *
     * @param[in] _other  the wrapper to move from.
     * @post   _other is empty.
     * @return *this.
     */
    move_only_function& operator=(
        move_only_function&& _other
    ) RE_STD_NOEXCEPT
    {
        if (this != &_other)
        {
            reset();
            m_ops    = _other.m_ops;
            m_invoke = _other.m_invoke;
            if (m_ops)
            {
                m_ops->m_move(m_buffer,
                              _other.m_buffer);
            }

            _other.m_ops    = 0;
            _other.m_invoke = 0;
        }

        return *this;
    }

    /**
     * @brief Declared deleted: a move_only_function does not copy.
     */
    move_only_function(
        const move_only_function&
    ) = delete;

    /**
     * @brief Declared deleted: a move_only_function does not copy-assign.
     *
     * @return nothing: deleted.
     */
    move_only_function& operator=(
        const move_only_function&
    ) = delete;

    /**
     * @brief Destroys the target, if any.
     */
    ~move_only_function()
    {
        reset();
    }

    /**
     * @brief Destroys the target, if any, and leaves the wrapper empty.
     */
    void reset() RE_STD_NOEXCEPT
    {
        if (m_ops)
        {
            m_ops->m_destroy(m_buffer);
            m_ops = 0;
            m_invoke = 0;
        }

        return;
    }

    /**
     * @brief Exchanges the targets of this wrapper and _other, by three moves.
     *
     * @param[in,out] _other  the wrapper to exchange with.
     */
    void swap(
        move_only_function& _other
    ) RE_STD_NOEXCEPT
    {
        move_only_function tmp(static_cast<move_only_function&&>(*this));
        *this = static_cast<move_only_function&&>(_other);
        _other = static_cast<move_only_function&&>(tmp);

        return;
    }

    /**
     * @brief Tests whether the wrapper holds a target.
     *
     * @return true when it does.
     */
    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ops != 0;
    }

    /**
     * @brief Calls the target as an lvalue with the arguments.
     *
     * @note    Calling an empty or moved-from wrapper is undefined, as std
     *          says; the header says why it is not checked.
     *
     * @param[in] _args  the arguments.
     * @pre    The wrapper holds a target.
     * @return the result, as Result.
     */
    Result operator()(
        Args... _args
    )
    {
        return m_invoke(const_cast<internal::func_buffer&>(this->m_buffer),
                        static_cast<Args&&>(_args)...);
    }
};

// move_only_function<Result(Args...) const>
//   class: target invoked as const the target&.
template<typename Result,
         typename... Args>
class move_only_function<Result(Args...) const>
{
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Result (*invoker_type)(internal::func_buffer&, Args&&...);

    internal::func_buffer     m_buffer;
    const internal::func_ops* m_ops;
    invoker_type              m_invoke;

    /**
     * @brief Calls the Target in _buffer as a const lvalue, through invoke: the
     *        call operator's erased step.
     *
     * @param[in,out] _buffer  the storage.
     * @param[in]     _args    the arguments, forwarded.
     * @return the result, as Result.
     */
    template<typename Target>
    static
    Result m_invoke_target(
        internal::func_buffer& _buffer,
        Args&&...              _args
    )
    {
        return static_cast<Result>(re_std::invoke(
            static_cast<const Target&>(
                internal::func_manager<Target>::get(_buffer)),
            static_cast<Args&&>(_args)...));
    }

public:
    // result_type
    //   type: the return type of the signature.
    typedef Result result_type;

    /**
     * @brief Makes an empty move_only_function<Result(Args...) const>.
     */
    move_only_function() RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    /**
     * @brief Makes an empty move_only_function<Result(Args...) const> from
     *        nullptr.
     */
    move_only_function(
        decltype(nullptr)
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    /**
     * @brief Wraps a decayed copy of _func, in the inline buffer when it fits,
     *        else on the heap; it is called as a const lvalue.
     *
     * @note    Not for a move_only_function itself.
     * @note    A null function pointer is wrapped as it is, so the wrapper is
     *          not empty; std makes it empty.
     *
     * @param[in] _func  the callable, forwarded.
     */
    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, move_only_function>::value,
                 int>::type = 0>
    move_only_function(
        Func&& _func
    )
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {
        typedef typename decay<Func>::type Target;
        internal::func_manager<Target>::construct(
            m_buffer, static_cast<Func&&>(_func));
        m_ops    = &internal::func_ops_holder<Target, false>::value;
        m_invoke = &m_invoke_target<Target>;

        return;
    }

    /**
     * @brief Moves the target out of _other.
     *
     * @param[in] _other  the wrapper to move from.
     * @post   _other is empty.
     */
    move_only_function(
        move_only_function&& _other
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(_other.m_ops),
          m_invoke(_other.m_invoke)
    {
        if (m_ops)
        {
            m_ops->m_move(m_buffer,
                          _other.m_buffer);
        }

        _other.m_ops    = 0;
        _other.m_invoke = 0;

        return;
    }

    /**
     * @brief Move-assigns: its target goes, then _other's comes.
     *
     * @param[in] _other  the wrapper to move from.
     * @post   _other is empty.
     * @return *this.
     */
    move_only_function& operator=(
        move_only_function&& _other
    ) RE_STD_NOEXCEPT
    {
        if (this != &_other)
        {
            reset();
            m_ops    = _other.m_ops;
            m_invoke = _other.m_invoke;
            if (m_ops)
            {
                m_ops->m_move(m_buffer,
                              _other.m_buffer);
            }

            _other.m_ops    = 0;
            _other.m_invoke = 0;
        }

        return *this;
    }

    /**
     * @brief Declared deleted: a move_only_function does not copy.
     */
    move_only_function(
        const move_only_function&
    ) = delete;

    /**
     * @brief Declared deleted: a move_only_function does not copy-assign.
     *
     * @return nothing: deleted.
     */
    move_only_function& operator=(
        const move_only_function&
    ) = delete;

    /**
     * @brief Destroys the target, if any.
     */
    ~move_only_function()
    {
        reset();
    }

    /**
     * @brief Destroys the target, if any, and leaves the wrapper empty.
     */
    void reset() RE_STD_NOEXCEPT
    {
        if (m_ops)
        {
            m_ops->m_destroy(m_buffer);
            m_ops = 0;
            m_invoke = 0;
        }

        return;
    }

    /**
     * @brief Exchanges the targets of this wrapper and _other, by three moves.
     *
     * @param[in,out] _other  the wrapper to exchange with.
     */
    void swap(
        move_only_function& _other
    ) RE_STD_NOEXCEPT
    {
        move_only_function tmp(static_cast<move_only_function&&>(*this));
        *this = static_cast<move_only_function&&>(_other);
        _other = static_cast<move_only_function&&>(tmp);

        return;
    }

    /**
     * @brief Tests whether the wrapper holds a target.
     *
     * @return true when it does.
     */
    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ops != 0;
    }

    /**
     * @brief Calls the target as a const lvalue with the arguments.
     *
     * @note    Calling an empty or moved-from wrapper is undefined, as std
     *          says; the header says why it is not checked.
     *
     * @param[in] _args  the arguments.
     * @pre    The wrapper holds a target.
     * @return the result, as Result.
     */
    Result operator()(
        Args... _args
    ) const
    {
        return m_invoke(const_cast<internal::func_buffer&>(this->m_buffer),
                        static_cast<Args&&>(_args)...);
    }
};

// move_only_function<Result(Args...) &>
//   class: target invoked as the target&.
template<typename Result,
         typename... Args>
class move_only_function<Result(Args...) &>
{
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Result (*invoker_type)(internal::func_buffer&, Args&&...);

    internal::func_buffer     m_buffer;
    const internal::func_ops* m_ops;
    invoker_type              m_invoke;

    /**
     * @brief Calls the Target in _buffer as an lvalue, through invoke: the call
     *        operator's erased step.
     *
     * @param[in,out] _buffer  the storage.
     * @param[in]     _args    the arguments, forwarded.
     * @return the result, as Result.
     */
    template<typename Target>
    static
    Result m_invoke_target(
        internal::func_buffer& _buffer,
        Args&&...              _args
    )
    {
        return static_cast<Result>(re_std::invoke(
            static_cast<Target&>(internal::func_manager<Target>::get(_buffer)),
            static_cast<Args&&>(_args)...));
    }

public:
    // result_type
    //   type: the return type of the signature.
    typedef Result result_type;

    /**
     * @brief Makes an empty move_only_function<Result(Args...) &>.
     */
    move_only_function() RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    /**
     * @brief Makes an empty move_only_function<Result(Args...) &> from nullptr.
     */
    move_only_function(
        decltype(nullptr)
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    /**
     * @brief Wraps a decayed copy of _func, in the inline buffer when it fits,
     *        else on the heap; it is called as an lvalue.
     *
     * @note    Not for a move_only_function itself.
     * @note    A null function pointer is wrapped as it is, so the wrapper is
     *          not empty; std makes it empty.
     *
     * @param[in] _func  the callable, forwarded.
     */
    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, move_only_function>::value,
                 int>::type = 0>
    move_only_function(
        Func&& _func
    )
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {
        typedef typename decay<Func>::type Target;
        internal::func_manager<Target>::construct(
            m_buffer, static_cast<Func&&>(_func));
        m_ops    = &internal::func_ops_holder<Target, false>::value;
        m_invoke = &m_invoke_target<Target>;

        return;
    }

    /**
     * @brief Moves the target out of _other.
     *
     * @param[in] _other  the wrapper to move from.
     * @post   _other is empty.
     */
    move_only_function(
        move_only_function&& _other
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(_other.m_ops),
          m_invoke(_other.m_invoke)
    {
        if (m_ops)
        {
            m_ops->m_move(m_buffer,
                          _other.m_buffer);
        }

        _other.m_ops    = 0;
        _other.m_invoke = 0;

        return;
    }

    /**
     * @brief Move-assigns: its target goes, then _other's comes.
     *
     * @param[in] _other  the wrapper to move from.
     * @post   _other is empty.
     * @return *this.
     */
    move_only_function& operator=(
        move_only_function&& _other
    ) RE_STD_NOEXCEPT
    {
        if (this != &_other)
        {
            reset();
            m_ops    = _other.m_ops;
            m_invoke = _other.m_invoke;
            if (m_ops)
            {
                m_ops->m_move(m_buffer,
                              _other.m_buffer);
            }

            _other.m_ops    = 0;
            _other.m_invoke = 0;
        }

        return *this;
    }

    /**
     * @brief Declared deleted: a move_only_function does not copy.
     */
    move_only_function(
        const move_only_function&
    ) = delete;

    /**
     * @brief Declared deleted: a move_only_function does not copy-assign.
     *
     * @return nothing: deleted.
     */
    move_only_function& operator=(
        const move_only_function&
    ) = delete;

    /**
     * @brief Destroys the target, if any.
     */
    ~move_only_function()
    {
        reset();
    }

    /**
     * @brief Destroys the target, if any, and leaves the wrapper empty.
     */
    void reset() RE_STD_NOEXCEPT
    {
        if (m_ops)
        {
            m_ops->m_destroy(m_buffer);
            m_ops = 0;
            m_invoke = 0;
        }

        return;
    }

    /**
     * @brief Exchanges the targets of this wrapper and _other, by three moves.
     *
     * @param[in,out] _other  the wrapper to exchange with.
     */
    void swap(
        move_only_function& _other
    ) RE_STD_NOEXCEPT
    {
        move_only_function tmp(static_cast<move_only_function&&>(*this));
        *this = static_cast<move_only_function&&>(_other);
        _other = static_cast<move_only_function&&>(tmp);

        return;
    }

    /**
     * @brief Tests whether the wrapper holds a target.
     *
     * @return true when it does.
     */
    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ops != 0;
    }

    /**
     * @brief Calls the target as an lvalue with the arguments.
     *
     * @note    Calling an empty or moved-from wrapper is undefined, as std
     *          says; the header says why it is not checked.
     *
     * @param[in] _args  the arguments.
     * @pre    The wrapper holds a target.
     * @return the result, as Result.
     */
    Result operator()(
        Args... _args
    ) &
    {
        return m_invoke(const_cast<internal::func_buffer&>(this->m_buffer),
                        static_cast<Args&&>(_args)...);
    }
};

// move_only_function<Result(Args...) const &>
//   class: target invoked as const the target&.
template<typename Result,
         typename... Args>
class move_only_function<Result(Args...) const &>
{
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Result (*invoker_type)(internal::func_buffer&, Args&&...);

    internal::func_buffer     m_buffer;
    const internal::func_ops* m_ops;
    invoker_type              m_invoke;

    /**
     * @brief Calls the Target in _buffer as a const lvalue, through invoke: the
     *        call operator's erased step.
     *
     * @param[in,out] _buffer  the storage.
     * @param[in]     _args    the arguments, forwarded.
     * @return the result, as Result.
     */
    template<typename Target>
    static
    Result m_invoke_target(
        internal::func_buffer& _buffer,
        Args&&...              _args
    )
    {
        return static_cast<Result>(re_std::invoke(
            static_cast<const Target&>(
                internal::func_manager<Target>::get(_buffer)),
            static_cast<Args&&>(_args)...));
    }

public:
    // result_type
    //   type: the return type of the signature.
    typedef Result result_type;

    /**
     * @brief Makes an empty move_only_function<Result(Args...) const &>.
     */
    move_only_function() RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    /**
     * @brief Makes an empty move_only_function<Result(Args...) const &> from
     *        nullptr.
     */
    move_only_function(
        decltype(nullptr)
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    /**
     * @brief Wraps a decayed copy of _func, in the inline buffer when it fits,
     *        else on the heap; it is called as a const lvalue.
     *
     * @note    Not for a move_only_function itself.
     * @note    A null function pointer is wrapped as it is, so the wrapper is
     *          not empty; std makes it empty.
     *
     * @param[in] _func  the callable, forwarded.
     */
    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, move_only_function>::value,
                 int>::type = 0>
    move_only_function(
        Func&& _func
    )
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {
        typedef typename decay<Func>::type Target;
        internal::func_manager<Target>::construct(
            m_buffer, static_cast<Func&&>(_func));
        m_ops    = &internal::func_ops_holder<Target, false>::value;
        m_invoke = &m_invoke_target<Target>;

        return;
    }

    /**
     * @brief Moves the target out of _other.
     *
     * @param[in] _other  the wrapper to move from.
     * @post   _other is empty.
     */
    move_only_function(
        move_only_function&& _other
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(_other.m_ops),
          m_invoke(_other.m_invoke)
    {
        if (m_ops)
        {
            m_ops->m_move(m_buffer,
                          _other.m_buffer);
        }

        _other.m_ops    = 0;
        _other.m_invoke = 0;

        return;
    }

    /**
     * @brief Move-assigns: its target goes, then _other's comes.
     *
     * @param[in] _other  the wrapper to move from.
     * @post   _other is empty.
     * @return *this.
     */
    move_only_function& operator=(
        move_only_function&& _other
    ) RE_STD_NOEXCEPT
    {
        if (this != &_other)
        {
            reset();
            m_ops    = _other.m_ops;
            m_invoke = _other.m_invoke;
            if (m_ops)
            {
                m_ops->m_move(m_buffer,
                              _other.m_buffer);
            }

            _other.m_ops    = 0;
            _other.m_invoke = 0;
        }

        return *this;
    }

    /**
     * @brief Declared deleted: a move_only_function does not copy.
     */
    move_only_function(
        const move_only_function&
    ) = delete;

    /**
     * @brief Declared deleted: a move_only_function does not copy-assign.
     *
     * @return nothing: deleted.
     */
    move_only_function& operator=(
        const move_only_function&
    ) = delete;

    /**
     * @brief Destroys the target, if any.
     */
    ~move_only_function()
    {
        reset();
    }

    /**
     * @brief Destroys the target, if any, and leaves the wrapper empty.
     */
    void reset() RE_STD_NOEXCEPT
    {
        if (m_ops)
        {
            m_ops->m_destroy(m_buffer);
            m_ops = 0;
            m_invoke = 0;
        }

        return;
    }

    /**
     * @brief Exchanges the targets of this wrapper and _other, by three moves.
     *
     * @param[in,out] _other  the wrapper to exchange with.
     */
    void swap(
        move_only_function& _other
    ) RE_STD_NOEXCEPT
    {
        move_only_function tmp(static_cast<move_only_function&&>(*this));
        *this = static_cast<move_only_function&&>(_other);
        _other = static_cast<move_only_function&&>(tmp);

        return;
    }

    /**
     * @brief Tests whether the wrapper holds a target.
     *
     * @return true when it does.
     */
    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ops != 0;
    }

    /**
     * @brief Calls the target as a const lvalue with the arguments.
     *
     * @note    Calling an empty or moved-from wrapper is undefined, as std
     *          says; the header says why it is not checked.
     *
     * @param[in] _args  the arguments.
     * @pre    The wrapper holds a target.
     * @return the result, as Result.
     */
    Result operator()(
        Args... _args
    ) const &
    {
        return m_invoke(const_cast<internal::func_buffer&>(this->m_buffer),
                        static_cast<Args&&>(_args)...);
    }
};

// move_only_function<Result(Args...) &&>
//   class: target invoked as the target&&.
template<typename Result,
         typename... Args>
class move_only_function<Result(Args...) &&>
{
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Result (*invoker_type)(internal::func_buffer&, Args&&...);

    internal::func_buffer     m_buffer;
    const internal::func_ops* m_ops;
    invoker_type              m_invoke;

    /**
     * @brief Calls the Target in _buffer as an rvalue, through invoke: the call
     *        operator's erased step.
     *
     * @param[in,out] _buffer  the storage.
     * @param[in]     _args    the arguments, forwarded.
     * @return the result, as Result.
     */
    template<typename Target>
    static
    Result m_invoke_target(
        internal::func_buffer& _buffer,
        Args&&...              _args
    )
    {
        return static_cast<Result>(re_std::invoke(
            static_cast<Target&&>(internal::func_manager<Target>::get(_buffer)),
            static_cast<Args&&>(_args)...));
    }

public:
    // result_type
    //   type: the return type of the signature.
    typedef Result result_type;

    /**
     * @brief Makes an empty move_only_function<Result(Args...) &&>.
     */
    move_only_function() RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    /**
     * @brief Makes an empty move_only_function<Result(Args...) &&> from
     *        nullptr.
     */
    move_only_function(
        decltype(nullptr)
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    /**
     * @brief Wraps a decayed copy of _func, in the inline buffer when it fits,
     *        else on the heap; it is called as an rvalue.
     *
     * @note    Not for a move_only_function itself.
     * @note    A null function pointer is wrapped as it is, so the wrapper is
     *          not empty; std makes it empty.
     *
     * @param[in] _func  the callable, forwarded.
     */
    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, move_only_function>::value,
                 int>::type = 0>
    move_only_function(
        Func&& _func
    )
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {
        typedef typename decay<Func>::type Target;
        internal::func_manager<Target>::construct(
            m_buffer, static_cast<Func&&>(_func));
        m_ops    = &internal::func_ops_holder<Target, false>::value;
        m_invoke = &m_invoke_target<Target>;

        return;
    }

    /**
     * @brief Moves the target out of _other.
     *
     * @param[in] _other  the wrapper to move from.
     * @post   _other is empty.
     */
    move_only_function(
        move_only_function&& _other
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(_other.m_ops),
          m_invoke(_other.m_invoke)
    {
        if (m_ops)
        {
            m_ops->m_move(m_buffer,
                          _other.m_buffer);
        }

        _other.m_ops    = 0;
        _other.m_invoke = 0;

        return;
    }

    /**
     * @brief Move-assigns: its target goes, then _other's comes.
     *
     * @param[in] _other  the wrapper to move from.
     * @post   _other is empty.
     * @return *this.
     */
    move_only_function& operator=(
        move_only_function&& _other
    ) RE_STD_NOEXCEPT
    {
        if (this != &_other)
        {
            reset();
            m_ops    = _other.m_ops;
            m_invoke = _other.m_invoke;
            if (m_ops)
            {
                m_ops->m_move(m_buffer,
                              _other.m_buffer);
            }

            _other.m_ops    = 0;
            _other.m_invoke = 0;
        }

        return *this;
    }

    /**
     * @brief Declared deleted: a move_only_function does not copy.
     */
    move_only_function(
        const move_only_function&
    ) = delete;

    /**
     * @brief Declared deleted: a move_only_function does not copy-assign.
     *
     * @return nothing: deleted.
     */
    move_only_function& operator=(
        const move_only_function&
    ) = delete;

    /**
     * @brief Destroys the target, if any.
     */
    ~move_only_function()
    {
        reset();
    }

    /**
     * @brief Destroys the target, if any, and leaves the wrapper empty.
     */
    void reset() RE_STD_NOEXCEPT
    {
        if (m_ops)
        {
            m_ops->m_destroy(m_buffer);
            m_ops = 0;
            m_invoke = 0;
        }

        return;
    }

    /**
     * @brief Exchanges the targets of this wrapper and _other, by three moves.
     *
     * @param[in,out] _other  the wrapper to exchange with.
     */
    void swap(
        move_only_function& _other
    ) RE_STD_NOEXCEPT
    {
        move_only_function tmp(static_cast<move_only_function&&>(*this));
        *this = static_cast<move_only_function&&>(_other);
        _other = static_cast<move_only_function&&>(tmp);

        return;
    }

    /**
     * @brief Tests whether the wrapper holds a target.
     *
     * @return true when it does.
     */
    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ops != 0;
    }

    /**
     * @brief Calls the target as an rvalue with the arguments.
     *
     * @note    Calling an empty or moved-from wrapper is undefined, as std
     *          says; the header says why it is not checked.
     *
     * @param[in] _args  the arguments.
     * @pre    The wrapper holds a target.
     * @return the result, as Result.
     */
    Result operator()(
        Args... _args
    ) &&
    {
        return m_invoke(const_cast<internal::func_buffer&>(this->m_buffer),
                        static_cast<Args&&>(_args)...);
    }
};

// move_only_function<Result(Args...) const &&>
//   class: target invoked as const the target&&.
template<typename Result,
         typename... Args>
class move_only_function<Result(Args...) const &&>
{
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Result (*invoker_type)(internal::func_buffer&, Args&&...);

    internal::func_buffer     m_buffer;
    const internal::func_ops* m_ops;
    invoker_type              m_invoke;

    /**
     * @brief Calls the Target in _buffer as a const rvalue, through invoke: the
     *        call operator's erased step.
     *
     * @param[in,out] _buffer  the storage.
     * @param[in]     _args    the arguments, forwarded.
     * @return the result, as Result.
     */
    template<typename Target>
    static
    Result m_invoke_target(
        internal::func_buffer& _buffer,
        Args&&...              _args
    )
    {
        return static_cast<Result>(re_std::invoke(
            static_cast<const Target&&>(
                internal::func_manager<Target>::get(_buffer)),
            static_cast<Args&&>(_args)...));
    }

public:
    // result_type
    //   type: the return type of the signature.
    typedef Result result_type;

    /**
     * @brief Makes an empty move_only_function<Result(Args...) const &&>.
     */
    move_only_function() RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    /**
     * @brief Makes an empty move_only_function<Result(Args...) const &&> from
     *        nullptr.
     */
    move_only_function(
        decltype(nullptr)
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    /**
     * @brief Wraps a decayed copy of _func, in the inline buffer when it fits,
     *        else on the heap; it is called as a const rvalue.
     *
     * @note    Not for a move_only_function itself.
     * @note    A null function pointer is wrapped as it is, so the wrapper is
     *          not empty; std makes it empty.
     *
     * @param[in] _func  the callable, forwarded.
     */
    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, move_only_function>::value,
                 int>::type = 0>
    move_only_function(
        Func&& _func
    )
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {
        typedef typename decay<Func>::type Target;
        internal::func_manager<Target>::construct(
            m_buffer, static_cast<Func&&>(_func));
        m_ops    = &internal::func_ops_holder<Target, false>::value;
        m_invoke = &m_invoke_target<Target>;

        return;
    }

    /**
     * @brief Moves the target out of _other.
     *
     * @param[in] _other  the wrapper to move from.
     * @post   _other is empty.
     */
    move_only_function(
        move_only_function&& _other
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(_other.m_ops),
          m_invoke(_other.m_invoke)
    {
        if (m_ops)
        {
            m_ops->m_move(m_buffer,
                          _other.m_buffer);
        }

        _other.m_ops    = 0;
        _other.m_invoke = 0;

        return;
    }

    /**
     * @brief Move-assigns: its target goes, then _other's comes.
     *
     * @param[in] _other  the wrapper to move from.
     * @post   _other is empty.
     * @return *this.
     */
    move_only_function& operator=(
        move_only_function&& _other
    ) RE_STD_NOEXCEPT
    {
        if (this != &_other)
        {
            reset();
            m_ops    = _other.m_ops;
            m_invoke = _other.m_invoke;
            if (m_ops)
            {
                m_ops->m_move(m_buffer,
                              _other.m_buffer);
            }

            _other.m_ops    = 0;
            _other.m_invoke = 0;
        }

        return *this;
    }

    /**
     * @brief Declared deleted: a move_only_function does not copy.
     */
    move_only_function(
        const move_only_function&
    ) = delete;

    /**
     * @brief Declared deleted: a move_only_function does not copy-assign.
     *
     * @return nothing: deleted.
     */
    move_only_function& operator=(
        const move_only_function&
    ) = delete;

    /**
     * @brief Destroys the target, if any.
     */
    ~move_only_function()
    {
        reset();
    }

    /**
     * @brief Destroys the target, if any, and leaves the wrapper empty.
     */
    void reset() RE_STD_NOEXCEPT
    {
        if (m_ops)
        {
            m_ops->m_destroy(m_buffer);
            m_ops = 0;
            m_invoke = 0;
        }

        return;
    }

    /**
     * @brief Exchanges the targets of this wrapper and _other, by three moves.
     *
     * @param[in,out] _other  the wrapper to exchange with.
     */
    void swap(
        move_only_function& _other
    ) RE_STD_NOEXCEPT
    {
        move_only_function tmp(static_cast<move_only_function&&>(*this));
        *this = static_cast<move_only_function&&>(_other);
        _other = static_cast<move_only_function&&>(tmp);

        return;
    }

    /**
     * @brief Tests whether the wrapper holds a target.
     *
     * @return true when it does.
     */
    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ops != 0;
    }

    /**
     * @brief Calls the target as a const rvalue with the arguments.
     *
     * @note    Calling an empty or moved-from wrapper is undefined, as std
     *          says; the header says why it is not checked.
     *
     * @param[in] _args  the arguments.
     * @pre    The wrapper holds a target.
     * @return the result, as Result.
     */
    Result operator()(
        Args... _args
    ) const &&
    {
        return m_invoke(const_cast<internal::func_buffer&>(this->m_buffer),
                        static_cast<Args&&>(_args)...);
    }
};

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
//   `R(Args...) noexcept` is a distinct TYPE only from C++17.

// move_only_function<Result(Args...) noexcept>
//   class: target invoked as the target&.
template<typename Result,
         typename... Args>
class move_only_function<Result(Args...) noexcept>
{
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Result (*invoker_type)(internal::func_buffer&, Args&&...);

    internal::func_buffer     m_buffer;
    const internal::func_ops* m_ops;
    invoker_type              m_invoke;

    /**
     * @brief Calls the Target in _buffer as an lvalue, through invoke: the call
     *        operator's erased step.
     *
     * @param[in,out] _buffer  the storage.
     * @param[in]     _args    the arguments, forwarded.
     * @return the result, as Result.
     */
    template<typename Target>
    static
    Result m_invoke_target(
        internal::func_buffer& _buffer,
        Args&&...              _args
    )
    {
        return static_cast<Result>(re_std::invoke(
            static_cast<Target&>(internal::func_manager<Target>::get(_buffer)),
            static_cast<Args&&>(_args)...));
    }

public:
    // result_type
    //   type: the return type of the signature.
    typedef Result result_type;

    /**
     * @brief Makes an empty move_only_function<Result(Args...) noexcept>.
     */
    move_only_function() RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    /**
     * @brief Makes an empty move_only_function<Result(Args...) noexcept> from
     *        nullptr.
     */
    move_only_function(
        decltype(nullptr)
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    /**
     * @brief Wraps a decayed copy of _func, in the inline buffer when it fits,
     *        else on the heap; it is called as an lvalue.
     *
     * @note    Not for a move_only_function itself.
     * @note    A null function pointer is wrapped as it is, so the wrapper is
     *          not empty; std makes it empty.
     *
     * @param[in] _func  the callable, forwarded.
     */
    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, move_only_function>::value,
                 int>::type = 0>
    move_only_function(
        Func&& _func
    )
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {
        typedef typename decay<Func>::type Target;
        internal::func_manager<Target>::construct(
            m_buffer, static_cast<Func&&>(_func));
        m_ops    = &internal::func_ops_holder<Target, false>::value;
        m_invoke = &m_invoke_target<Target>;

        return;
    }

    /**
     * @brief Moves the target out of _other.
     *
     * @param[in] _other  the wrapper to move from.
     * @post   _other is empty.
     */
    move_only_function(
        move_only_function&& _other
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(_other.m_ops),
          m_invoke(_other.m_invoke)
    {
        if (m_ops)
        {
            m_ops->m_move(m_buffer,
                          _other.m_buffer);
        }

        _other.m_ops    = 0;
        _other.m_invoke = 0;

        return;
    }

    /**
     * @brief Move-assigns: its target goes, then _other's comes.
     *
     * @param[in] _other  the wrapper to move from.
     * @post   _other is empty.
     * @return *this.
     */
    move_only_function& operator=(
        move_only_function&& _other
    ) RE_STD_NOEXCEPT
    {
        if (this != &_other)
        {
            reset();
            m_ops    = _other.m_ops;
            m_invoke = _other.m_invoke;
            if (m_ops)
            {
                m_ops->m_move(m_buffer,
                              _other.m_buffer);
            }

            _other.m_ops    = 0;
            _other.m_invoke = 0;
        }

        return *this;
    }

    /**
     * @brief Declared deleted: a move_only_function does not copy.
     */
    move_only_function(
        const move_only_function&
    ) = delete;

    /**
     * @brief Declared deleted: a move_only_function does not copy-assign.
     *
     * @return nothing: deleted.
     */
    move_only_function& operator=(
        const move_only_function&
    ) = delete;

    /**
     * @brief Destroys the target, if any.
     */
    ~move_only_function()
    {
        reset();
    }

    /**
     * @brief Destroys the target, if any, and leaves the wrapper empty.
     */
    void reset() RE_STD_NOEXCEPT
    {
        if (m_ops)
        {
            m_ops->m_destroy(m_buffer);
            m_ops = 0;
            m_invoke = 0;
        }

        return;
    }

    /**
     * @brief Exchanges the targets of this wrapper and _other, by three moves.
     *
     * @param[in,out] _other  the wrapper to exchange with.
     */
    void swap(
        move_only_function& _other
    ) RE_STD_NOEXCEPT
    {
        move_only_function tmp(static_cast<move_only_function&&>(*this));
        *this = static_cast<move_only_function&&>(_other);
        _other = static_cast<move_only_function&&>(tmp);

        return;
    }

    /**
     * @brief Tests whether the wrapper holds a target.
     *
     * @return true when it does.
     */
    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ops != 0;
    }

    /**
     * @brief Calls the target as an lvalue with the arguments.
     *
     * @note    Calling an empty or moved-from wrapper is undefined, as std
     *          says; the header says why it is not checked.
     *
     * @param[in] _args  the arguments.
     * @pre    The wrapper holds a target.
     * @return the result, as Result.
     */
    Result operator()(
        Args... _args
    ) RE_STD_NOEXCEPT
    {
        return m_invoke(const_cast<internal::func_buffer&>(this->m_buffer),
                        static_cast<Args&&>(_args)...);
    }
};

// move_only_function<Result(Args...) const noexcept>
//   class: target invoked as const the target&.
template<typename Result,
         typename... Args>
class move_only_function<Result(Args...) const noexcept>
{
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Result (*invoker_type)(internal::func_buffer&, Args&&...);

    internal::func_buffer     m_buffer;
    const internal::func_ops* m_ops;
    invoker_type              m_invoke;

    /**
     * @brief Calls the Target in _buffer as a const lvalue, through invoke: the
     *        call operator's erased step.
     *
     * @param[in,out] _buffer  the storage.
     * @param[in]     _args    the arguments, forwarded.
     * @return the result, as Result.
     */
    template<typename Target>
    static
    Result m_invoke_target(
        internal::func_buffer& _buffer,
        Args&&...              _args
    )
    {
        return static_cast<Result>(re_std::invoke(
            static_cast<const Target&>(
                internal::func_manager<Target>::get(_buffer)),
            static_cast<Args&&>(_args)...));
    }

public:
    // result_type
    //   type: the return type of the signature.
    typedef Result result_type;

    /**
     * @brief Makes an empty move_only_function<Result(Args...) const noexcept>.
     */
    move_only_function() RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    /**
     * @brief Makes an empty move_only_function<Result(Args...) const noexcept>
     *        from nullptr.
     */
    move_only_function(
        decltype(nullptr)
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    /**
     * @brief Wraps a decayed copy of _func, in the inline buffer when it fits,
     *        else on the heap; it is called as a const lvalue.
     *
     * @note    Not for a move_only_function itself.
     * @note    A null function pointer is wrapped as it is, so the wrapper is
     *          not empty; std makes it empty.
     *
     * @param[in] _func  the callable, forwarded.
     */
    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, move_only_function>::value,
                 int>::type = 0>
    move_only_function(
        Func&& _func
    )
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {
        typedef typename decay<Func>::type Target;
        internal::func_manager<Target>::construct(
            m_buffer, static_cast<Func&&>(_func));
        m_ops    = &internal::func_ops_holder<Target, false>::value;
        m_invoke = &m_invoke_target<Target>;

        return;
    }

    /**
     * @brief Moves the target out of _other.
     *
     * @param[in] _other  the wrapper to move from.
     * @post   _other is empty.
     */
    move_only_function(
        move_only_function&& _other
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(_other.m_ops),
          m_invoke(_other.m_invoke)
    {
        if (m_ops)
        {
            m_ops->m_move(m_buffer,
                          _other.m_buffer);
        }

        _other.m_ops    = 0;
        _other.m_invoke = 0;

        return;
    }

    /**
     * @brief Move-assigns: its target goes, then _other's comes.
     *
     * @param[in] _other  the wrapper to move from.
     * @post   _other is empty.
     * @return *this.
     */
    move_only_function& operator=(
        move_only_function&& _other
    ) RE_STD_NOEXCEPT
    {
        if (this != &_other)
        {
            reset();
            m_ops    = _other.m_ops;
            m_invoke = _other.m_invoke;
            if (m_ops)
            {
                m_ops->m_move(m_buffer,
                              _other.m_buffer);
            }

            _other.m_ops    = 0;
            _other.m_invoke = 0;
        }

        return *this;
    }

    /**
     * @brief Declared deleted: a move_only_function does not copy.
     */
    move_only_function(
        const move_only_function&
    ) = delete;

    /**
     * @brief Declared deleted: a move_only_function does not copy-assign.
     *
     * @return nothing: deleted.
     */
    move_only_function& operator=(
        const move_only_function&
    ) = delete;

    /**
     * @brief Destroys the target, if any.
     */
    ~move_only_function()
    {
        reset();
    }

    /**
     * @brief Destroys the target, if any, and leaves the wrapper empty.
     */
    void reset() RE_STD_NOEXCEPT
    {
        if (m_ops)
        {
            m_ops->m_destroy(m_buffer);
            m_ops = 0;
            m_invoke = 0;
        }

        return;
    }

    /**
     * @brief Exchanges the targets of this wrapper and _other, by three moves.
     *
     * @param[in,out] _other  the wrapper to exchange with.
     */
    void swap(
        move_only_function& _other
    ) RE_STD_NOEXCEPT
    {
        move_only_function tmp(static_cast<move_only_function&&>(*this));
        *this = static_cast<move_only_function&&>(_other);
        _other = static_cast<move_only_function&&>(tmp);

        return;
    }

    /**
     * @brief Tests whether the wrapper holds a target.
     *
     * @return true when it does.
     */
    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ops != 0;
    }

    /**
     * @brief Calls the target as a const lvalue with the arguments.
     *
     * @note    Calling an empty or moved-from wrapper is undefined, as std
     *          says; the header says why it is not checked.
     *
     * @param[in] _args  the arguments.
     * @pre    The wrapper holds a target.
     * @return the result, as Result.
     */
    Result operator()(
        Args... _args
    ) const RE_STD_NOEXCEPT
    {
        return m_invoke(const_cast<internal::func_buffer&>(this->m_buffer),
                        static_cast<Args&&>(_args)...);
    }
};

// move_only_function<Result(Args...) & noexcept>
//   class: target invoked as the target&.
template<typename Result,
         typename... Args>
class move_only_function<Result(Args...) & noexcept>
{
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Result (*invoker_type)(internal::func_buffer&, Args&&...);

    internal::func_buffer     m_buffer;
    const internal::func_ops* m_ops;
    invoker_type              m_invoke;

    /**
     * @brief Calls the Target in _buffer as an lvalue, through invoke: the call
     *        operator's erased step.
     *
     * @param[in,out] _buffer  the storage.
     * @param[in]     _args    the arguments, forwarded.
     * @return the result, as Result.
     */
    template<typename Target>
    static
    Result m_invoke_target(
        internal::func_buffer& _buffer,
        Args&&...              _args
    )
    {
        return static_cast<Result>(re_std::invoke(
            static_cast<Target&>(internal::func_manager<Target>::get(_buffer)),
            static_cast<Args&&>(_args)...));
    }

public:
    // result_type
    //   type: the return type of the signature.
    typedef Result result_type;

    /**
     * @brief Makes an empty move_only_function<Result(Args...) & noexcept>.
     */
    move_only_function() RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    /**
     * @brief Makes an empty move_only_function<Result(Args...) & noexcept> from
     *        nullptr.
     */
    move_only_function(
        decltype(nullptr)
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    /**
     * @brief Wraps a decayed copy of _func, in the inline buffer when it fits,
     *        else on the heap; it is called as an lvalue.
     *
     * @note    Not for a move_only_function itself.
     * @note    A null function pointer is wrapped as it is, so the wrapper is
     *          not empty; std makes it empty.
     *
     * @param[in] _func  the callable, forwarded.
     */
    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, move_only_function>::value,
                 int>::type = 0>
    move_only_function(
        Func&& _func
    )
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {
        typedef typename decay<Func>::type Target;
        internal::func_manager<Target>::construct(
            m_buffer, static_cast<Func&&>(_func));
        m_ops    = &internal::func_ops_holder<Target, false>::value;
        m_invoke = &m_invoke_target<Target>;

        return;
    }

    /**
     * @brief Moves the target out of _other.
     *
     * @param[in] _other  the wrapper to move from.
     * @post   _other is empty.
     */
    move_only_function(
        move_only_function&& _other
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(_other.m_ops),
          m_invoke(_other.m_invoke)
    {
        if (m_ops)
        {
            m_ops->m_move(m_buffer,
                          _other.m_buffer);
        }

        _other.m_ops    = 0;
        _other.m_invoke = 0;

        return;
    }

    /**
     * @brief Move-assigns: its target goes, then _other's comes.
     *
     * @param[in] _other  the wrapper to move from.
     * @post   _other is empty.
     * @return *this.
     */
    move_only_function& operator=(
        move_only_function&& _other
    ) RE_STD_NOEXCEPT
    {
        if (this != &_other)
        {
            reset();
            m_ops    = _other.m_ops;
            m_invoke = _other.m_invoke;
            if (m_ops)
            {
                m_ops->m_move(m_buffer,
                              _other.m_buffer);
            }

            _other.m_ops    = 0;
            _other.m_invoke = 0;
        }

        return *this;
    }

    /**
     * @brief Declared deleted: a move_only_function does not copy.
     */
    move_only_function(
        const move_only_function&
    ) = delete;

    /**
     * @brief Declared deleted: a move_only_function does not copy-assign.
     *
     * @return nothing: deleted.
     */
    move_only_function& operator=(
        const move_only_function&
    ) = delete;

    /**
     * @brief Destroys the target, if any.
     */
    ~move_only_function()
    {
        reset();
    }

    /**
     * @brief Destroys the target, if any, and leaves the wrapper empty.
     */
    void reset() RE_STD_NOEXCEPT
    {
        if (m_ops)
        {
            m_ops->m_destroy(m_buffer);
            m_ops = 0;
            m_invoke = 0;
        }

        return;
    }

    /**
     * @brief Exchanges the targets of this wrapper and _other, by three moves.
     *
     * @param[in,out] _other  the wrapper to exchange with.
     */
    void swap(
        move_only_function& _other
    ) RE_STD_NOEXCEPT
    {
        move_only_function tmp(static_cast<move_only_function&&>(*this));
        *this = static_cast<move_only_function&&>(_other);
        _other = static_cast<move_only_function&&>(tmp);

        return;
    }

    /**
     * @brief Tests whether the wrapper holds a target.
     *
     * @return true when it does.
     */
    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ops != 0;
    }

    /**
     * @brief Calls the target as an lvalue with the arguments.
     *
     * @note    Calling an empty or moved-from wrapper is undefined, as std
     *          says; the header says why it is not checked.
     *
     * @param[in] _args  the arguments.
     * @pre    The wrapper holds a target.
     * @return the result, as Result.
     */
    Result operator()(
        Args... _args
    ) & RE_STD_NOEXCEPT
    {
        return m_invoke(const_cast<internal::func_buffer&>(this->m_buffer),
                        static_cast<Args&&>(_args)...);
    }
};

// move_only_function<Result(Args...) const & noexcept>
//   class: target invoked as const the target&.
template<typename Result,
         typename... Args>
class move_only_function<Result(Args...) const & noexcept>
{
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Result (*invoker_type)(internal::func_buffer&, Args&&...);

    internal::func_buffer     m_buffer;
    const internal::func_ops* m_ops;
    invoker_type              m_invoke;

    /**
     * @brief Calls the Target in _buffer as a const lvalue, through invoke: the
     *        call operator's erased step.
     *
     * @param[in,out] _buffer  the storage.
     * @param[in]     _args    the arguments, forwarded.
     * @return the result, as Result.
     */
    template<typename Target>
    static
    Result m_invoke_target(
        internal::func_buffer& _buffer,
        Args&&...              _args
    )
    {
        return static_cast<Result>(re_std::invoke(
            static_cast<const Target&>(
                internal::func_manager<Target>::get(_buffer)),
            static_cast<Args&&>(_args)...));
    }

public:
    // result_type
    //   type: the return type of the signature.
    typedef Result result_type;

    /**
     * @brief Makes an empty move_only_function<Result(Args...) const &
     *        noexcept>.
     */
    move_only_function() RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    /**
     * @brief Makes an empty move_only_function<Result(Args...) const &
     *        noexcept> from nullptr.
     */
    move_only_function(
        decltype(nullptr)
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    /**
     * @brief Wraps a decayed copy of _func, in the inline buffer when it fits,
     *        else on the heap; it is called as a const lvalue.
     *
     * @note    Not for a move_only_function itself.
     * @note    A null function pointer is wrapped as it is, so the wrapper is
     *          not empty; std makes it empty.
     *
     * @param[in] _func  the callable, forwarded.
     */
    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, move_only_function>::value,
                 int>::type = 0>
    move_only_function(
        Func&& _func
    )
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {
        typedef typename decay<Func>::type Target;
        internal::func_manager<Target>::construct(
            m_buffer, static_cast<Func&&>(_func));
        m_ops    = &internal::func_ops_holder<Target, false>::value;
        m_invoke = &m_invoke_target<Target>;

        return;
    }

    /**
     * @brief Moves the target out of _other.
     *
     * @param[in] _other  the wrapper to move from.
     * @post   _other is empty.
     */
    move_only_function(
        move_only_function&& _other
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(_other.m_ops),
          m_invoke(_other.m_invoke)
    {
        if (m_ops)
        {
            m_ops->m_move(m_buffer,
                          _other.m_buffer);
        }

        _other.m_ops    = 0;
        _other.m_invoke = 0;

        return;
    }

    /**
     * @brief Move-assigns: its target goes, then _other's comes.
     *
     * @param[in] _other  the wrapper to move from.
     * @post   _other is empty.
     * @return *this.
     */
    move_only_function& operator=(
        move_only_function&& _other
    ) RE_STD_NOEXCEPT
    {
        if (this != &_other)
        {
            reset();
            m_ops    = _other.m_ops;
            m_invoke = _other.m_invoke;
            if (m_ops)
            {
                m_ops->m_move(m_buffer,
                              _other.m_buffer);
            }

            _other.m_ops    = 0;
            _other.m_invoke = 0;
        }

        return *this;
    }

    /**
     * @brief Declared deleted: a move_only_function does not copy.
     */
    move_only_function(
        const move_only_function&
    ) = delete;

    /**
     * @brief Declared deleted: a move_only_function does not copy-assign.
     *
     * @return nothing: deleted.
     */
    move_only_function& operator=(
        const move_only_function&
    ) = delete;

    /**
     * @brief Destroys the target, if any.
     */
    ~move_only_function()
    {
        reset();
    }

    /**
     * @brief Destroys the target, if any, and leaves the wrapper empty.
     */
    void reset() RE_STD_NOEXCEPT
    {
        if (m_ops)
        {
            m_ops->m_destroy(m_buffer);
            m_ops = 0;
            m_invoke = 0;
        }

        return;
    }

    /**
     * @brief Exchanges the targets of this wrapper and _other, by three moves.
     *
     * @param[in,out] _other  the wrapper to exchange with.
     */
    void swap(
        move_only_function& _other
    ) RE_STD_NOEXCEPT
    {
        move_only_function tmp(static_cast<move_only_function&&>(*this));
        *this = static_cast<move_only_function&&>(_other);
        _other = static_cast<move_only_function&&>(tmp);

        return;
    }

    /**
     * @brief Tests whether the wrapper holds a target.
     *
     * @return true when it does.
     */
    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ops != 0;
    }

    /**
     * @brief Calls the target as a const lvalue with the arguments.
     *
     * @note    Calling an empty or moved-from wrapper is undefined, as std
     *          says; the header says why it is not checked.
     *
     * @param[in] _args  the arguments.
     * @pre    The wrapper holds a target.
     * @return the result, as Result.
     */
    Result operator()(
        Args... _args
    ) const & RE_STD_NOEXCEPT
    {
        return m_invoke(const_cast<internal::func_buffer&>(this->m_buffer),
                        static_cast<Args&&>(_args)...);
    }
};

// move_only_function<Result(Args...) && noexcept>
//   class: target invoked as the target&&.
template<typename Result,
         typename... Args>
class move_only_function<Result(Args...) && noexcept>
{
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Result (*invoker_type)(internal::func_buffer&, Args&&...);

    internal::func_buffer     m_buffer;
    const internal::func_ops* m_ops;
    invoker_type              m_invoke;

    /**
     * @brief Calls the Target in _buffer as an rvalue, through invoke: the call
     *        operator's erased step.
     *
     * @param[in,out] _buffer  the storage.
     * @param[in]     _args    the arguments, forwarded.
     * @return the result, as Result.
     */
    template<typename Target>
    static
    Result m_invoke_target(
        internal::func_buffer& _buffer,
        Args&&...              _args
    )
    {
        return static_cast<Result>(re_std::invoke(
            static_cast<Target&&>(internal::func_manager<Target>::get(_buffer)),
            static_cast<Args&&>(_args)...));
    }

public:
    // result_type
    //   type: the return type of the signature.
    typedef Result result_type;

    /**
     * @brief Makes an empty move_only_function<Result(Args...) && noexcept>.
     */
    move_only_function() RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    /**
     * @brief Makes an empty move_only_function<Result(Args...) && noexcept>
     *        from nullptr.
     */
    move_only_function(
        decltype(nullptr)
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    /**
     * @brief Wraps a decayed copy of _func, in the inline buffer when it fits,
     *        else on the heap; it is called as an rvalue.
     *
     * @note    Not for a move_only_function itself.
     * @note    A null function pointer is wrapped as it is, so the wrapper is
     *          not empty; std makes it empty.
     *
     * @param[in] _func  the callable, forwarded.
     */
    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, move_only_function>::value,
                 int>::type = 0>
    move_only_function(
        Func&& _func
    )
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {
        typedef typename decay<Func>::type Target;
        internal::func_manager<Target>::construct(
            m_buffer, static_cast<Func&&>(_func));
        m_ops    = &internal::func_ops_holder<Target, false>::value;
        m_invoke = &m_invoke_target<Target>;

        return;
    }

    /**
     * @brief Moves the target out of _other.
     *
     * @param[in] _other  the wrapper to move from.
     * @post   _other is empty.
     */
    move_only_function(
        move_only_function&& _other
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(_other.m_ops),
          m_invoke(_other.m_invoke)
    {
        if (m_ops)
        {
            m_ops->m_move(m_buffer,
                          _other.m_buffer);
        }

        _other.m_ops    = 0;
        _other.m_invoke = 0;

        return;
    }

    /**
     * @brief Move-assigns: its target goes, then _other's comes.
     *
     * @param[in] _other  the wrapper to move from.
     * @post   _other is empty.
     * @return *this.
     */
    move_only_function& operator=(
        move_only_function&& _other
    ) RE_STD_NOEXCEPT
    {
        if (this != &_other)
        {
            reset();
            m_ops    = _other.m_ops;
            m_invoke = _other.m_invoke;
            if (m_ops)
            {
                m_ops->m_move(m_buffer,
                              _other.m_buffer);
            }

            _other.m_ops    = 0;
            _other.m_invoke = 0;
        }

        return *this;
    }

    /**
     * @brief Declared deleted: a move_only_function does not copy.
     */
    move_only_function(
        const move_only_function&
    ) = delete;

    /**
     * @brief Declared deleted: a move_only_function does not copy-assign.
     *
     * @return nothing: deleted.
     */
    move_only_function& operator=(
        const move_only_function&
    ) = delete;

    /**
     * @brief Destroys the target, if any.
     */
    ~move_only_function()
    {
        reset();
    }

    /**
     * @brief Destroys the target, if any, and leaves the wrapper empty.
     */
    void reset() RE_STD_NOEXCEPT
    {
        if (m_ops)
        {
            m_ops->m_destroy(m_buffer);
            m_ops = 0;
            m_invoke = 0;
        }

        return;
    }

    /**
     * @brief Exchanges the targets of this wrapper and _other, by three moves.
     *
     * @param[in,out] _other  the wrapper to exchange with.
     */
    void swap(
        move_only_function& _other
    ) RE_STD_NOEXCEPT
    {
        move_only_function tmp(static_cast<move_only_function&&>(*this));
        *this = static_cast<move_only_function&&>(_other);
        _other = static_cast<move_only_function&&>(tmp);

        return;
    }

    /**
     * @brief Tests whether the wrapper holds a target.
     *
     * @return true when it does.
     */
    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ops != 0;
    }

    /**
     * @brief Calls the target as an rvalue with the arguments.
     *
     * @note    Calling an empty or moved-from wrapper is undefined, as std
     *          says; the header says why it is not checked.
     *
     * @param[in] _args  the arguments.
     * @pre    The wrapper holds a target.
     * @return the result, as Result.
     */
    Result operator()(
        Args... _args
    ) && RE_STD_NOEXCEPT
    {
        return m_invoke(const_cast<internal::func_buffer&>(this->m_buffer),
                        static_cast<Args&&>(_args)...);
    }
};

// move_only_function<Result(Args...) const && noexcept>
//   class: target invoked as const the target&&.
template<typename Result,
         typename... Args>
class move_only_function<Result(Args...) const && noexcept>
{
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Result (*invoker_type)(internal::func_buffer&, Args&&...);

    internal::func_buffer     m_buffer;
    const internal::func_ops* m_ops;
    invoker_type              m_invoke;

    /**
     * @brief Calls the Target in _buffer as a const rvalue, through invoke: the
     *        call operator's erased step.
     *
     * @param[in,out] _buffer  the storage.
     * @param[in]     _args    the arguments, forwarded.
     * @return the result, as Result.
     */
    template<typename Target>
    static
    Result m_invoke_target(
        internal::func_buffer& _buffer,
        Args&&...              _args
    )
    {
        return static_cast<Result>(re_std::invoke(
            static_cast<const Target&&>(
                internal::func_manager<Target>::get(_buffer)),
            static_cast<Args&&>(_args)...));
    }

public:
    // result_type
    //   type: the return type of the signature.
    typedef Result result_type;

    /**
     * @brief Makes an empty move_only_function<Result(Args...) const &&
     *        noexcept>.
     */
    move_only_function() RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    /**
     * @brief Makes an empty move_only_function<Result(Args...) const &&
     *        noexcept> from nullptr.
     */
    move_only_function(
        decltype(nullptr)
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    /**
     * @brief Wraps a decayed copy of _func, in the inline buffer when it fits,
     *        else on the heap; it is called as a const rvalue.
     *
     * @note    Not for a move_only_function itself.
     * @note    A null function pointer is wrapped as it is, so the wrapper is
     *          not empty; std makes it empty.
     *
     * @param[in] _func  the callable, forwarded.
     */
    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, move_only_function>::value,
                 int>::type = 0>
    move_only_function(
        Func&& _func
    )
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {
        typedef typename decay<Func>::type Target;
        internal::func_manager<Target>::construct(
            m_buffer, static_cast<Func&&>(_func));
        m_ops    = &internal::func_ops_holder<Target, false>::value;
        m_invoke = &m_invoke_target<Target>;

        return;
    }

    /**
     * @brief Moves the target out of _other.
     *
     * @param[in] _other  the wrapper to move from.
     * @post   _other is empty.
     */
    move_only_function(
        move_only_function&& _other
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(_other.m_ops),
          m_invoke(_other.m_invoke)
    {
        if (m_ops)
        {
            m_ops->m_move(m_buffer,
                          _other.m_buffer);
        }

        _other.m_ops    = 0;
        _other.m_invoke = 0;

        return;
    }

    /**
     * @brief Move-assigns: its target goes, then _other's comes.
     *
     * @param[in] _other  the wrapper to move from.
     * @post   _other is empty.
     * @return *this.
     */
    move_only_function& operator=(
        move_only_function&& _other
    ) RE_STD_NOEXCEPT
    {
        if (this != &_other)
        {
            reset();
            m_ops    = _other.m_ops;
            m_invoke = _other.m_invoke;
            if (m_ops)
            {
                m_ops->m_move(m_buffer,
                              _other.m_buffer);
            }

            _other.m_ops    = 0;
            _other.m_invoke = 0;
        }

        return *this;
    }

    /**
     * @brief Declared deleted: a move_only_function does not copy.
     */
    move_only_function(
        const move_only_function&
    ) = delete;

    /**
     * @brief Declared deleted: a move_only_function does not copy-assign.
     *
     * @return nothing: deleted.
     */
    move_only_function& operator=(
        const move_only_function&
    ) = delete;

    /**
     * @brief Destroys the target, if any.
     */
    ~move_only_function()
    {
        reset();
    }

    /**
     * @brief Destroys the target, if any, and leaves the wrapper empty.
     */
    void reset() RE_STD_NOEXCEPT
    {
        if (m_ops)
        {
            m_ops->m_destroy(m_buffer);
            m_ops = 0;
            m_invoke = 0;
        }

        return;
    }

    /**
     * @brief Exchanges the targets of this wrapper and _other, by three moves.
     *
     * @param[in,out] _other  the wrapper to exchange with.
     */
    void swap(
        move_only_function& _other
    ) RE_STD_NOEXCEPT
    {
        move_only_function tmp(static_cast<move_only_function&&>(*this));
        *this = static_cast<move_only_function&&>(_other);
        _other = static_cast<move_only_function&&>(tmp);

        return;
    }

    /**
     * @brief Tests whether the wrapper holds a target.
     *
     * @return true when it does.
     */
    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ops != 0;
    }

    /**
     * @brief Calls the target as a const rvalue with the arguments.
     *
     * @note    Calling an empty or moved-from wrapper is undefined, as std
     *          says; the header says why it is not checked.
     *
     * @param[in] _args  the arguments.
     * @pre    The wrapper holds a target.
     * @return the result, as Result.
     */
    Result operator()(
        Args... _args
    ) const && RE_STD_NOEXCEPT
    {
        return m_invoke(const_cast<internal::func_buffer&>(this->m_buffer),
                        static_cast<Args&&>(_args)...);
    }
};

#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

}  // re_std
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_FUNCTIONAL_MOVE_ONLY_FUNCTION_HPP
