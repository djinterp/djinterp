/*******************************************************************************
* djinterp [re_std]                                        copyable_function.hpp
*
* copyable_function class header:
*   copyable_function - an OWNING type-erased callable, copyable, honouring the signature's qualifiers.
*
*   The copyable counterpart of move_only_function, and the intended successor
to std::function: same const-correctness, same qualifier handling, but
copyable. It differs from std::function in that the signature's cv and ref
qualifiers are honoured rather than ignored.
*
*   THE SIGNATURE'S QUALIFIERS ARE PART OF THE TYPE, and honouring that is the
* whole reason this file has twelve specialisations rather than one.
* `copyable_function<void() const>` must be callable on a const wrapper and must invoke
* the target as const; `copyable_function<void() &&>` must only be callable on an rvalue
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
*   STD IS C++26; re_std IS C++11 (noexcept signature forms C++17).
*   `R(Args...) noexcept` only became a distinct TYPE in C++17, so those six
* specialisations cannot exist below it - not a re_std limitation but a
* language one.  Everything else needs only variadic templates and
* ref-qualified member functions, both C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::copyable_function and re_std::Target, part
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
* path:      /inc/re_std/cpp/functional/copyable_function.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_FUNCTIONAL_COPYABLE_FUNCTION_HPP
#define RE_STD_FUNCTIONAL_COPYABLE_FUNCTION_HPP 1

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

// copyable_function
//   class: primary template, deliberately undefined - only function-type
// specialisations are valid, so a non-signature argument is a clear error.
template<typename Signature>
class copyable_function;

// copyable_function<Result(Args...)>
//   class: target invoked as the target&.
template<typename Result,
         typename... Args>
class copyable_function<Result(Args...)>
{
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Result (*invoker_type)(internal::func_buffer&, Args&&...);

    internal::func_buffer     m_buffer;
    const internal::func_ops* m_ops;
    invoker_type              m_invoke;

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

    copyable_function() RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    copyable_function(
        decltype(nullptr)
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, copyable_function>::value,
                 int>::type = 0>
    copyable_function(
        Func&& _func
    )
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {
        typedef typename decay<Func>::type Target;
        internal::func_manager<Target>::construct(
            m_buffer, static_cast<Func&&>(_func));
        m_ops    = &internal::func_ops_holder<Target, true>::value;
        m_invoke = &m_invoke_target<Target>;

        return;
    }

    copyable_function(
        copyable_function&& _other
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

    copyable_function& operator=(
        copyable_function&& _other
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

    copyable_function(
        const copyable_function& _other
    )
        : m_buffer(),
          m_ops(_other.m_ops),
          m_invoke(_other.m_invoke)
    {
        if (m_ops)
        {
            m_ops->m_copy(m_buffer,
                          _other.m_buffer);
        }

        return;
    }

    copyable_function& operator=(
        const copyable_function& _other
    )
    {
        if (this != &_other)
        {
            copyable_function tmp(_other);
            swap(tmp);
        }

        return *this;
    }

    ~copyable_function()
    {
        reset();
    }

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

    void swap(
        copyable_function& _other
    ) RE_STD_NOEXCEPT
    {
        copyable_function tmp(static_cast<copyable_function&&>(*this));
        *this = static_cast<copyable_function&&>(_other);
        _other = static_cast<copyable_function&&>(tmp);

        return;
    }

    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ops != 0;
    }

    //   undefined when empty, per std - see the header note.
    Result operator()(
        Args... _args
    )
    {
        return m_invoke(const_cast<internal::func_buffer&>(this->m_buffer),
                        static_cast<Args&&>(_args)...);
    }
};

// copyable_function<Result(Args...) const>
//   class: target invoked as const the target&.
template<typename Result,
         typename... Args>
class copyable_function<Result(Args...) const>
{
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Result (*invoker_type)(internal::func_buffer&, Args&&...);

    internal::func_buffer     m_buffer;
    const internal::func_ops* m_ops;
    invoker_type              m_invoke;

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

    copyable_function() RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    copyable_function(
        decltype(nullptr)
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, copyable_function>::value,
                 int>::type = 0>
    copyable_function(
        Func&& _func
    )
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {
        typedef typename decay<Func>::type Target;
        internal::func_manager<Target>::construct(
            m_buffer, static_cast<Func&&>(_func));
        m_ops    = &internal::func_ops_holder<Target, true>::value;
        m_invoke = &m_invoke_target<Target>;

        return;
    }

    copyable_function(
        copyable_function&& _other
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

    copyable_function& operator=(
        copyable_function&& _other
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

    copyable_function(
        const copyable_function& _other
    )
        : m_buffer(),
          m_ops(_other.m_ops),
          m_invoke(_other.m_invoke)
    {
        if (m_ops)
        {
            m_ops->m_copy(m_buffer,
                          _other.m_buffer);
        }

        return;
    }

    copyable_function& operator=(
        const copyable_function& _other
    )
    {
        if (this != &_other)
        {
            copyable_function tmp(_other);
            swap(tmp);
        }

        return *this;
    }

    ~copyable_function()
    {
        reset();
    }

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

    void swap(
        copyable_function& _other
    ) RE_STD_NOEXCEPT
    {
        copyable_function tmp(static_cast<copyable_function&&>(*this));
        *this = static_cast<copyable_function&&>(_other);
        _other = static_cast<copyable_function&&>(tmp);

        return;
    }

    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ops != 0;
    }

    //   undefined when empty, per std - see the header note.
    Result operator()(
        Args... _args
    ) const
    {
        return m_invoke(const_cast<internal::func_buffer&>(this->m_buffer),
                        static_cast<Args&&>(_args)...);
    }
};

// copyable_function<Result(Args...) &>
//   class: target invoked as the target&.
template<typename Result,
         typename... Args>
class copyable_function<Result(Args...) &>
{
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Result (*invoker_type)(internal::func_buffer&, Args&&...);

    internal::func_buffer     m_buffer;
    const internal::func_ops* m_ops;
    invoker_type              m_invoke;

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

    copyable_function() RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    copyable_function(
        decltype(nullptr)
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, copyable_function>::value,
                 int>::type = 0>
    copyable_function(
        Func&& _func
    )
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {
        typedef typename decay<Func>::type Target;
        internal::func_manager<Target>::construct(
            m_buffer, static_cast<Func&&>(_func));
        m_ops    = &internal::func_ops_holder<Target, true>::value;
        m_invoke = &m_invoke_target<Target>;

        return;
    }

    copyable_function(
        copyable_function&& _other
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

    copyable_function& operator=(
        copyable_function&& _other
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

    copyable_function(
        const copyable_function& _other
    )
        : m_buffer(),
          m_ops(_other.m_ops),
          m_invoke(_other.m_invoke)
    {
        if (m_ops)
        {
            m_ops->m_copy(m_buffer,
                          _other.m_buffer);
        }

        return;
    }

    copyable_function& operator=(
        const copyable_function& _other
    )
    {
        if (this != &_other)
        {
            copyable_function tmp(_other);
            swap(tmp);
        }

        return *this;
    }

    ~copyable_function()
    {
        reset();
    }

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

    void swap(
        copyable_function& _other
    ) RE_STD_NOEXCEPT
    {
        copyable_function tmp(static_cast<copyable_function&&>(*this));
        *this = static_cast<copyable_function&&>(_other);
        _other = static_cast<copyable_function&&>(tmp);

        return;
    }

    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ops != 0;
    }

    //   undefined when empty, per std - see the header note.
    Result operator()(
        Args... _args
    ) &
    {
        return m_invoke(const_cast<internal::func_buffer&>(this->m_buffer),
                        static_cast<Args&&>(_args)...);
    }
};

// copyable_function<Result(Args...) const &>
//   class: target invoked as const the target&.
template<typename Result,
         typename... Args>
class copyable_function<Result(Args...) const &>
{
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Result (*invoker_type)(internal::func_buffer&, Args&&...);

    internal::func_buffer     m_buffer;
    const internal::func_ops* m_ops;
    invoker_type              m_invoke;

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

    copyable_function() RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    copyable_function(
        decltype(nullptr)
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, copyable_function>::value,
                 int>::type = 0>
    copyable_function(
        Func&& _func
    )
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {
        typedef typename decay<Func>::type Target;
        internal::func_manager<Target>::construct(
            m_buffer, static_cast<Func&&>(_func));
        m_ops    = &internal::func_ops_holder<Target, true>::value;
        m_invoke = &m_invoke_target<Target>;

        return;
    }

    copyable_function(
        copyable_function&& _other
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

    copyable_function& operator=(
        copyable_function&& _other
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

    copyable_function(
        const copyable_function& _other
    )
        : m_buffer(),
          m_ops(_other.m_ops),
          m_invoke(_other.m_invoke)
    {
        if (m_ops)
        {
            m_ops->m_copy(m_buffer,
                          _other.m_buffer);
        }

        return;
    }

    copyable_function& operator=(
        const copyable_function& _other
    )
    {
        if (this != &_other)
        {
            copyable_function tmp(_other);
            swap(tmp);
        }

        return *this;
    }

    ~copyable_function()
    {
        reset();
    }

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

    void swap(
        copyable_function& _other
    ) RE_STD_NOEXCEPT
    {
        copyable_function tmp(static_cast<copyable_function&&>(*this));
        *this = static_cast<copyable_function&&>(_other);
        _other = static_cast<copyable_function&&>(tmp);

        return;
    }

    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ops != 0;
    }

    //   undefined when empty, per std - see the header note.
    Result operator()(
        Args... _args
    ) const &
    {
        return m_invoke(const_cast<internal::func_buffer&>(this->m_buffer),
                        static_cast<Args&&>(_args)...);
    }
};

// copyable_function<Result(Args...) &&>
//   class: target invoked as the target&&.
template<typename Result,
         typename... Args>
class copyable_function<Result(Args...) &&>
{
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Result (*invoker_type)(internal::func_buffer&, Args&&...);

    internal::func_buffer     m_buffer;
    const internal::func_ops* m_ops;
    invoker_type              m_invoke;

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

    copyable_function() RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    copyable_function(
        decltype(nullptr)
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, copyable_function>::value,
                 int>::type = 0>
    copyable_function(
        Func&& _func
    )
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {
        typedef typename decay<Func>::type Target;
        internal::func_manager<Target>::construct(
            m_buffer, static_cast<Func&&>(_func));
        m_ops    = &internal::func_ops_holder<Target, true>::value;
        m_invoke = &m_invoke_target<Target>;

        return;
    }

    copyable_function(
        copyable_function&& _other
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

    copyable_function& operator=(
        copyable_function&& _other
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

    copyable_function(
        const copyable_function& _other
    )
        : m_buffer(),
          m_ops(_other.m_ops),
          m_invoke(_other.m_invoke)
    {
        if (m_ops)
        {
            m_ops->m_copy(m_buffer,
                          _other.m_buffer);
        }

        return;
    }

    copyable_function& operator=(
        const copyable_function& _other
    )
    {
        if (this != &_other)
        {
            copyable_function tmp(_other);
            swap(tmp);
        }

        return *this;
    }

    ~copyable_function()
    {
        reset();
    }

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

    void swap(
        copyable_function& _other
    ) RE_STD_NOEXCEPT
    {
        copyable_function tmp(static_cast<copyable_function&&>(*this));
        *this = static_cast<copyable_function&&>(_other);
        _other = static_cast<copyable_function&&>(tmp);

        return;
    }

    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ops != 0;
    }

    //   undefined when empty, per std - see the header note.
    Result operator()(
        Args... _args
    ) &&
    {
        return m_invoke(const_cast<internal::func_buffer&>(this->m_buffer),
                        static_cast<Args&&>(_args)...);
    }
};

// copyable_function<Result(Args...) const &&>
//   class: target invoked as const the target&&.
template<typename Result,
         typename... Args>
class copyable_function<Result(Args...) const &&>
{
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Result (*invoker_type)(internal::func_buffer&, Args&&...);

    internal::func_buffer     m_buffer;
    const internal::func_ops* m_ops;
    invoker_type              m_invoke;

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

    copyable_function() RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    copyable_function(
        decltype(nullptr)
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, copyable_function>::value,
                 int>::type = 0>
    copyable_function(
        Func&& _func
    )
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {
        typedef typename decay<Func>::type Target;
        internal::func_manager<Target>::construct(
            m_buffer, static_cast<Func&&>(_func));
        m_ops    = &internal::func_ops_holder<Target, true>::value;
        m_invoke = &m_invoke_target<Target>;

        return;
    }

    copyable_function(
        copyable_function&& _other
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

    copyable_function& operator=(
        copyable_function&& _other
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

    copyable_function(
        const copyable_function& _other
    )
        : m_buffer(),
          m_ops(_other.m_ops),
          m_invoke(_other.m_invoke)
    {
        if (m_ops)
        {
            m_ops->m_copy(m_buffer,
                          _other.m_buffer);
        }

        return;
    }

    copyable_function& operator=(
        const copyable_function& _other
    )
    {
        if (this != &_other)
        {
            copyable_function tmp(_other);
            swap(tmp);
        }

        return *this;
    }

    ~copyable_function()
    {
        reset();
    }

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

    void swap(
        copyable_function& _other
    ) RE_STD_NOEXCEPT
    {
        copyable_function tmp(static_cast<copyable_function&&>(*this));
        *this = static_cast<copyable_function&&>(_other);
        _other = static_cast<copyable_function&&>(tmp);

        return;
    }

    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ops != 0;
    }

    //   undefined when empty, per std - see the header note.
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

// copyable_function<Result(Args...) noexcept>
//   class: target invoked as the target&.
template<typename Result,
         typename... Args>
class copyable_function<Result(Args...) noexcept>
{
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Result (*invoker_type)(internal::func_buffer&, Args&&...);

    internal::func_buffer     m_buffer;
    const internal::func_ops* m_ops;
    invoker_type              m_invoke;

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

    copyable_function() RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    copyable_function(
        decltype(nullptr)
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, copyable_function>::value,
                 int>::type = 0>
    copyable_function(
        Func&& _func
    )
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {
        typedef typename decay<Func>::type Target;
        internal::func_manager<Target>::construct(
            m_buffer, static_cast<Func&&>(_func));
        m_ops    = &internal::func_ops_holder<Target, true>::value;
        m_invoke = &m_invoke_target<Target>;

        return;
    }

    copyable_function(
        copyable_function&& _other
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

    copyable_function& operator=(
        copyable_function&& _other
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

    copyable_function(
        const copyable_function& _other
    )
        : m_buffer(),
          m_ops(_other.m_ops),
          m_invoke(_other.m_invoke)
    {
        if (m_ops)
        {
            m_ops->m_copy(m_buffer,
                          _other.m_buffer);
        }

        return;
    }

    copyable_function& operator=(
        const copyable_function& _other
    )
    {
        if (this != &_other)
        {
            copyable_function tmp(_other);
            swap(tmp);
        }

        return *this;
    }

    ~copyable_function()
    {
        reset();
    }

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

    void swap(
        copyable_function& _other
    ) RE_STD_NOEXCEPT
    {
        copyable_function tmp(static_cast<copyable_function&&>(*this));
        *this = static_cast<copyable_function&&>(_other);
        _other = static_cast<copyable_function&&>(tmp);

        return;
    }

    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ops != 0;
    }

    //   undefined when empty, per std - see the header note.
    Result operator()(
        Args... _args
    ) RE_STD_NOEXCEPT
    {
        return m_invoke(const_cast<internal::func_buffer&>(this->m_buffer),
                        static_cast<Args&&>(_args)...);
    }
};

// copyable_function<Result(Args...) const noexcept>
//   class: target invoked as const the target&.
template<typename Result,
         typename... Args>
class copyable_function<Result(Args...) const noexcept>
{
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Result (*invoker_type)(internal::func_buffer&, Args&&...);

    internal::func_buffer     m_buffer;
    const internal::func_ops* m_ops;
    invoker_type              m_invoke;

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

    copyable_function() RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    copyable_function(
        decltype(nullptr)
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, copyable_function>::value,
                 int>::type = 0>
    copyable_function(
        Func&& _func
    )
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {
        typedef typename decay<Func>::type Target;
        internal::func_manager<Target>::construct(
            m_buffer, static_cast<Func&&>(_func));
        m_ops    = &internal::func_ops_holder<Target, true>::value;
        m_invoke = &m_invoke_target<Target>;

        return;
    }

    copyable_function(
        copyable_function&& _other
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

    copyable_function& operator=(
        copyable_function&& _other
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

    copyable_function(
        const copyable_function& _other
    )
        : m_buffer(),
          m_ops(_other.m_ops),
          m_invoke(_other.m_invoke)
    {
        if (m_ops)
        {
            m_ops->m_copy(m_buffer,
                          _other.m_buffer);
        }

        return;
    }

    copyable_function& operator=(
        const copyable_function& _other
    )
    {
        if (this != &_other)
        {
            copyable_function tmp(_other);
            swap(tmp);
        }

        return *this;
    }

    ~copyable_function()
    {
        reset();
    }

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

    void swap(
        copyable_function& _other
    ) RE_STD_NOEXCEPT
    {
        copyable_function tmp(static_cast<copyable_function&&>(*this));
        *this = static_cast<copyable_function&&>(_other);
        _other = static_cast<copyable_function&&>(tmp);

        return;
    }

    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ops != 0;
    }

    //   undefined when empty, per std - see the header note.
    Result operator()(
        Args... _args
    ) const RE_STD_NOEXCEPT
    {
        return m_invoke(const_cast<internal::func_buffer&>(this->m_buffer),
                        static_cast<Args&&>(_args)...);
    }
};

// copyable_function<Result(Args...) & noexcept>
//   class: target invoked as the target&.
template<typename Result,
         typename... Args>
class copyable_function<Result(Args...) & noexcept>
{
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Result (*invoker_type)(internal::func_buffer&, Args&&...);

    internal::func_buffer     m_buffer;
    const internal::func_ops* m_ops;
    invoker_type              m_invoke;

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

    copyable_function() RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    copyable_function(
        decltype(nullptr)
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, copyable_function>::value,
                 int>::type = 0>
    copyable_function(
        Func&& _func
    )
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {
        typedef typename decay<Func>::type Target;
        internal::func_manager<Target>::construct(
            m_buffer, static_cast<Func&&>(_func));
        m_ops    = &internal::func_ops_holder<Target, true>::value;
        m_invoke = &m_invoke_target<Target>;

        return;
    }

    copyable_function(
        copyable_function&& _other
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

    copyable_function& operator=(
        copyable_function&& _other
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

    copyable_function(
        const copyable_function& _other
    )
        : m_buffer(),
          m_ops(_other.m_ops),
          m_invoke(_other.m_invoke)
    {
        if (m_ops)
        {
            m_ops->m_copy(m_buffer,
                          _other.m_buffer);
        }

        return;
    }

    copyable_function& operator=(
        const copyable_function& _other
    )
    {
        if (this != &_other)
        {
            copyable_function tmp(_other);
            swap(tmp);
        }

        return *this;
    }

    ~copyable_function()
    {
        reset();
    }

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

    void swap(
        copyable_function& _other
    ) RE_STD_NOEXCEPT
    {
        copyable_function tmp(static_cast<copyable_function&&>(*this));
        *this = static_cast<copyable_function&&>(_other);
        _other = static_cast<copyable_function&&>(tmp);

        return;
    }

    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ops != 0;
    }

    //   undefined when empty, per std - see the header note.
    Result operator()(
        Args... _args
    ) & RE_STD_NOEXCEPT
    {
        return m_invoke(const_cast<internal::func_buffer&>(this->m_buffer),
                        static_cast<Args&&>(_args)...);
    }
};

// copyable_function<Result(Args...) const & noexcept>
//   class: target invoked as const the target&.
template<typename Result,
         typename... Args>
class copyable_function<Result(Args...) const & noexcept>
{
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Result (*invoker_type)(internal::func_buffer&, Args&&...);

    internal::func_buffer     m_buffer;
    const internal::func_ops* m_ops;
    invoker_type              m_invoke;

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

    copyable_function() RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    copyable_function(
        decltype(nullptr)
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, copyable_function>::value,
                 int>::type = 0>
    copyable_function(
        Func&& _func
    )
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {
        typedef typename decay<Func>::type Target;
        internal::func_manager<Target>::construct(
            m_buffer, static_cast<Func&&>(_func));
        m_ops    = &internal::func_ops_holder<Target, true>::value;
        m_invoke = &m_invoke_target<Target>;

        return;
    }

    copyable_function(
        copyable_function&& _other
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

    copyable_function& operator=(
        copyable_function&& _other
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

    copyable_function(
        const copyable_function& _other
    )
        : m_buffer(),
          m_ops(_other.m_ops),
          m_invoke(_other.m_invoke)
    {
        if (m_ops)
        {
            m_ops->m_copy(m_buffer,
                          _other.m_buffer);
        }

        return;
    }

    copyable_function& operator=(
        const copyable_function& _other
    )
    {
        if (this != &_other)
        {
            copyable_function tmp(_other);
            swap(tmp);
        }

        return *this;
    }

    ~copyable_function()
    {
        reset();
    }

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

    void swap(
        copyable_function& _other
    ) RE_STD_NOEXCEPT
    {
        copyable_function tmp(static_cast<copyable_function&&>(*this));
        *this = static_cast<copyable_function&&>(_other);
        _other = static_cast<copyable_function&&>(tmp);

        return;
    }

    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ops != 0;
    }

    //   undefined when empty, per std - see the header note.
    Result operator()(
        Args... _args
    ) const & RE_STD_NOEXCEPT
    {
        return m_invoke(const_cast<internal::func_buffer&>(this->m_buffer),
                        static_cast<Args&&>(_args)...);
    }
};

// copyable_function<Result(Args...) && noexcept>
//   class: target invoked as the target&&.
template<typename Result,
         typename... Args>
class copyable_function<Result(Args...) && noexcept>
{
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Result (*invoker_type)(internal::func_buffer&, Args&&...);

    internal::func_buffer     m_buffer;
    const internal::func_ops* m_ops;
    invoker_type              m_invoke;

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

    copyable_function() RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    copyable_function(
        decltype(nullptr)
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, copyable_function>::value,
                 int>::type = 0>
    copyable_function(
        Func&& _func
    )
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {
        typedef typename decay<Func>::type Target;
        internal::func_manager<Target>::construct(
            m_buffer, static_cast<Func&&>(_func));
        m_ops    = &internal::func_ops_holder<Target, true>::value;
        m_invoke = &m_invoke_target<Target>;

        return;
    }

    copyable_function(
        copyable_function&& _other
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

    copyable_function& operator=(
        copyable_function&& _other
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

    copyable_function(
        const copyable_function& _other
    )
        : m_buffer(),
          m_ops(_other.m_ops),
          m_invoke(_other.m_invoke)
    {
        if (m_ops)
        {
            m_ops->m_copy(m_buffer,
                          _other.m_buffer);
        }

        return;
    }

    copyable_function& operator=(
        const copyable_function& _other
    )
    {
        if (this != &_other)
        {
            copyable_function tmp(_other);
            swap(tmp);
        }

        return *this;
    }

    ~copyable_function()
    {
        reset();
    }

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

    void swap(
        copyable_function& _other
    ) RE_STD_NOEXCEPT
    {
        copyable_function tmp(static_cast<copyable_function&&>(*this));
        *this = static_cast<copyable_function&&>(_other);
        _other = static_cast<copyable_function&&>(tmp);

        return;
    }

    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ops != 0;
    }

    //   undefined when empty, per std - see the header note.
    Result operator()(
        Args... _args
    ) && RE_STD_NOEXCEPT
    {
        return m_invoke(const_cast<internal::func_buffer&>(this->m_buffer),
                        static_cast<Args&&>(_args)...);
    }
};

// copyable_function<Result(Args...) const && noexcept>
//   class: target invoked as const the target&&.
template<typename Result,
         typename... Args>
class copyable_function<Result(Args...) const && noexcept>
{
    // invoker_type
    //   type: a pointer to the function that calls the stored target with the
    // arguments.
    typedef Result (*invoker_type)(internal::func_buffer&, Args&&...);

    internal::func_buffer     m_buffer;
    const internal::func_ops* m_ops;
    invoker_type              m_invoke;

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

    copyable_function() RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    copyable_function(
        decltype(nullptr)
    ) RE_STD_NOEXCEPT
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {}

    template<typename Func,
             typename enable_if<
                 !is_same<typename decay<Func>::type, copyable_function>::value,
                 int>::type = 0>
    copyable_function(
        Func&& _func
    )
        : m_buffer(),
          m_ops(0),
          m_invoke(0)
    {
        typedef typename decay<Func>::type Target;
        internal::func_manager<Target>::construct(
            m_buffer, static_cast<Func&&>(_func));
        m_ops    = &internal::func_ops_holder<Target, true>::value;
        m_invoke = &m_invoke_target<Target>;

        return;
    }

    copyable_function(
        copyable_function&& _other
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

    copyable_function& operator=(
        copyable_function&& _other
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

    copyable_function(
        const copyable_function& _other
    )
        : m_buffer(),
          m_ops(_other.m_ops),
          m_invoke(_other.m_invoke)
    {
        if (m_ops)
        {
            m_ops->m_copy(m_buffer,
                          _other.m_buffer);
        }

        return;
    }

    copyable_function& operator=(
        const copyable_function& _other
    )
    {
        if (this != &_other)
        {
            copyable_function tmp(_other);
            swap(tmp);
        }

        return *this;
    }

    ~copyable_function()
    {
        reset();
    }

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

    void swap(
        copyable_function& _other
    ) RE_STD_NOEXCEPT
    {
        copyable_function tmp(static_cast<copyable_function&&>(*this));
        *this = static_cast<copyable_function&&>(_other);
        _other = static_cast<copyable_function&&>(tmp);

        return;
    }

    explicit
    operator bool() const RE_STD_NOEXCEPT
    {
        return m_ops != 0;
    }

    //   undefined when empty, per std - see the header note.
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


#endif  // RE_STD_FUNCTIONAL_COPYABLE_FUNCTION_HPP
