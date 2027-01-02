/*******************************************************************************
* djinterp [db]                                               database_async.hpp
*
* Operations that do not block, over the C layers' calls that do not wait.
*   DAsyncOperation<Result> is one operation of a connection or a prepared
* statement - connect_async, execute_query_async, execute_update_async,
* execute_async - made without waiting on the network: start() begins it,
* pending() says what it waits for, as the C layers' dj_db_pending does, and
* resume() goes on with what came, as dj_db_wait, until done(). result() then
* gives what the blocking operation returns: its value, or its failure. The
* program waits however it likes - poll(2), its own event loop - on the
* socket and the deadline pending() names; the operation never waits.
*   SQLite has no socket and nothing to wait for: its operations are done as
* soon as they start. With libmysqlclient, which has no statement calls that
* do not block, a prepared statement's operation fails, D_DB_UNSUPPORTED.
*   While an operation is under way, from its start until it is done, it
* holds its connection as a stream's run does: every other operation of the
* connection, and of its statements, fails with the layer's busy code. An
* operation destroyed while under way abandons it, which leaves the
* connection lost: reconnect() makes another. cancel() asks
* the server to stop what the operation runs, from a connection of its own,
* and the operation goes on to its end - the server's refusal, or its
* result where it finished first.
*   From C++20, an operation is awaited in a coroutine with on(loop), the
* loop being the program's own (concepts::db_event_loop): told what to wait
* for and whom to wake (DDbWakeup), it calls the wakeup with what came. No
* loop is imposed.
*   An operation belongs to the connection or the statement that made it,
* which must outlive it and stay where it is while it is under way. Not
* copyable; movable. Not thread-safe, as nothing of core/db is.
*
* HOW TO USE
* ----------
*     auto op = db.execute_update_async("UPDATE t SET x = x + 1");
*     op.start();
*     while (!op.done())
*     {
*         unsigned came = wait_for(op.pending());  // poll(2), or a loop
*         op.resume(came);
*     }
*     db::DResult<re_std::int64_t> changed = op.result();
*
*   From C++20, co_await op.on(loop) in a coroutine, with the program's own
* event loop.
*
* OPTIONS
* -------
*   cancel() asks the server to stop what an operation runs. The loop for on()
* is the program's, any type concepts::db_event_loop accepts.
*
* CONFIGURATION
* -------------
*   C++17, below which the header compiles to nothing; it has no knob of its
* own. What does not block is the client's: libmysqlclient's prepared
* statements, and MongoDB's connection, refuse with D_DB_UNSUPPORTED.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/database_async.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.24
*                                                            revised: 2026.12.30
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONFIGURATION
    -------------
    1.  Levels
         1.  D_INTERNAL_DB_ASYNC_AWAIT
2.  OPERATIONS
    ----------
    1.  Their steps
         1.  async_steps
         2.  at_once_steps
    2.  The operation
         1.  DAsyncOperation
3.  AWAITING
    --------
    1.  The loop
         1.  DDbWakeup
         2.  db_event_loop
    2.  The awaitable
         1.  DAsyncAwaitable
4.  DEFINITIONS
    -----------
    1.  The operation
    2.  The awaitable
*/

#ifndef DJINTERP_DB_DATABASE_ASYNC_HPP
#define DJINTERP_DB_DATABASE_ASYNC_HPP 1

// djinterp
#include "../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <functional>   // std::function
#include <memory>       // std::unique_ptr
#include <optional>     // std::optional
#include <utility>      // std::move
// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "db_common.hpp"              // NS_DB
#include "db_failure.hpp"             // DFailure, DResult
#include "../c/db_common.h"           // dj_db_pending, dj_db_wait, D_DB_*


//==============================================================================
// 1.  CONFIGURATION
//==============================================================================

// 1.1    Levels
//------------------------------------------------------------------------------
// 1.1.1
// D_INTERNAL_DB_ASYNC_AWAIT
//   constant: 1 from C++20 where the language and the library have
// coroutines and concepts: DAsyncOperation's on(loop), awaited. The
// language's coroutines are asked of the compiler by their own name too,
// __cpp_impl_coroutine, which env's D_ENV_CPP_FEATURE_LANG_IMPL_COROUTINE
// misspells (__cpp_IMPL_coroutine) and so never reports.
#if ( (D_ENV_LANG_IS_CPP20_OR_HIGHER)              &&                         \
      ( defined(__cpp_impl_coroutine) ||                                      \
        (D_ENV_CPP_FEATURE_LANG_IMPL_COROUTINE) )  &&                         \
      (D_ENV_CPP_FEATURE_STL_COROUTINE)            &&                         \
      (D_ENV_CPP_FEATURE_LANG_CONCEPTS)            &&                         \
      (D_ENV_CPP_FEATURE_STL_CONCEPTS) )
    #define D_INTERNAL_DB_ASYNC_AWAIT 1
#else
    #define D_INTERNAL_DB_ASYNC_AWAIT 0
#endif

#if D_INTERNAL_DB_ASYNC_AWAIT
    #include <coroutine>  // std::coroutine_handle
#endif  // D_INTERNAL_DB_ASYNC_AWAIT

NS_DJINTERP
NS_DB


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

// 2.1    Their steps
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.1.1
    // async_steps
    //   class template: what one kind of operation does, behind
    // DAsyncOperation: begun once, advanced with what came until it is done,
    // its result then taken once. begin and advance answer true once done,
    // false while waiting - `_pending` then saying for what - or the failure
    // the blocking operation returns, which the operation keeps for
    // result(); ended lets the connection go, done or failed; cancel asks
    // the server to stop it; abandon gives it up while it waits, as the
    // operation is destroyed.
    template<typename Result>
    class async_steps
    {
    public:
        virtual
        ~async_steps() = default;

        virtual
        DResult<bool> begin(
            dj_db_pending& _pending
        ) = 0;

        virtual
        DResult<bool> advance(
            unsigned       _events,
            dj_db_pending& _pending
        ) = 0;

        virtual
        DResult<Result> take() = 0;

        virtual
        void ended() noexcept = 0;

        virtual
        DResult<void> cancel() = 0;

        virtual
        void abandon() noexcept = 0;
    };

    // 2.1.2
    // at_once_steps
    //   class template: an operation a vendor makes without waiting on
    // anything - SQLite's, which has no socket - done as it begins: the
    // blocking operation run, its result or its failure kept.
    template<typename Result>
    class at_once_steps final : public async_steps<Result>
    {
    public:
        explicit
        at_once_steps(
            std::function<DResult<Result>()> _run
        )
            : m_run(std::move(_run)),
              m_value()
        {}

        DResult<bool> begin(
            dj_db_pending& _pending
        ) override
        {
            static_cast<void>(_pending);

            m_value.emplace(m_run());

            return true;
        }

        DResult<bool> advance(
            unsigned       _events,
            dj_db_pending& _pending
        ) override
        {
            static_cast<void>(_events);
            static_cast<void>(_pending);

            return true;
        }

        DResult<Result> take() override
        {
            DResult<Result> taken = std::move(*m_value);

            m_value.reset();

            return taken;
        }

        void ended() noexcept override
        {
            return;
        }

        DResult<void> cancel() override
        {
            return DResult<void>();
        }

        void abandon() noexcept override
        {
            return;
        }

    private:
        std::function<DResult<Result>()> m_run;
        std::optional<DResult<Result>>    m_value;
    };

NS_END  // internal

// 2.2    The operation
//------------------------------------------------------------------------------
// 2.2.1
// DAsyncOperation
//   class template: one operation that does not block, as the banner
// describes. Before start() it has done nothing; from then until done() it
// is under way, holding its connection; once done, result() hands over its
// result, or its failure, once. An operation made empty - default
// constructed, or moved from - has nothing to start. Calling a member out
// of that order - resume() before start() or after done(), result()
// before done() or twice - breaks a precondition: std::logic_error where
// exceptions are on, the program ended where they are off
// (db_failure.hpp). Not copyable; movable.
template<typename Result>
class DAsyncOperation
{
private:
    // DPhase
    //   enum: where the operation is.
    enum class DPhase
    {
        idle,      // not started
        waiting,   // under way
        finished,  // done, its result or failure kept
        handed     // done, its result handed over
    };

public:
    using result_type = Result;

    DAsyncOperation() noexcept;

    explicit
    DAsyncOperation(
        std::unique_ptr<internal::async_steps<Result>> _steps
    ) noexcept;

    DAsyncOperation(
        const DAsyncOperation& _other
    ) = delete;

    DAsyncOperation& operator=(
        const DAsyncOperation& _other
    ) = delete;

    DAsyncOperation(
        DAsyncOperation&& _other
    ) noexcept;

    DAsyncOperation& operator=(
        DAsyncOperation&& _other
    ) noexcept;

    ~DAsyncOperation();

    /**
     * @brief Begins the operation.
     *
     * @note A failure is the operation's, kept for result(), which hands it
     *       over.
     *
     * @pre The operation is not empty, and not started: otherwise a broken
     *      precondition, std::logic_error.
     * @post The operation is under way, or done - SQLite's always, and any
     *       that needed nothing it had to wait for, or that failed.
     */
    void start();

    /**
     * @brief Goes on with the operation, given what came.
     *
     * @param[in] _events  what came, as dj_db_wait: the socket readable,
     *                     writable, or the deadline passed.
     * @pre The operation is under way: otherwise a broken precondition,
     *      std::logic_error.
     * @post The operation is under way still, pending() saying for what, or
     *       done.
     */
    void resume(
        unsigned _events
    );

    // state - whether the operation was started, and whether it is done;
    // what it waits for while under way, nothing pending otherwise
    bool started() const noexcept;

    bool done() const noexcept;

    const dj_db_pending& pending() const noexcept;

    /**
     * @brief Hands over the operation's result, once it is done.
     *
     * @pre The operation is done, and its result not yet handed over:
     *      otherwise a broken precondition, std::logic_error.
     * @return what the blocking operation returns: its value, or its
     *         failure.
     */
    D_NODISCARD DResult<Result> result();

    /**
     * @brief Asks the server to stop what the operation runs.
     *
     * @note The request goes from a connection of its own, which it makes
     *       and closes, waiting for both; the operation goes on, and ends
     *       with the server's refusal - 1317 on MariaDB and MySQL, 57014 on
     *       PostgreSQL - or with its result, where it finished first. A
     *       request the server receives before it has begun the statement
     *       may be lost - MariaDB discards a KILL QUERY between statements
     *       - so a caller that must stop the statement asks once the
     *       server runs it. A connect has nothing to stop; destroying it
     *       abandons it.
     *
     * @return nothing; a query failure when the request cannot be made.
     *         Nothing is asked of an operation not under way.
     */
    D_NODISCARD DResult<void> cancel();

#if D_INTERNAL_DB_ASYNC_AWAIT
    /**
     * @brief Awaits the operation in a coroutine, waiting through the
     *        program's own loop.
     *
     * @param[in] _loop  the loop, which outlives the awaiting.
     * @return the awaitable: co_await starts the operation if it has not
     *         been, waits through `_loop` until it is done, and gives what
     *         result() gives.
     */
    template<typename Loop>
    auto on(
        Loop& _loop
    );
#endif  // D_INTERNAL_DB_ASYNC_AWAIT

private:
    // m_run - one step of the steps, its failure kept: done, the result
    // taken and the connection let go
    void m_run(
        DResult<bool> _stepped
    ) noexcept;

    // m_abandon - the steps given up while under way
    void m_abandon() noexcept;

    // m_unpend - nothing pending
    void m_unpend() noexcept;

    std::unique_ptr<internal::async_steps<Result>> m_steps;
    dj_db_pending                                   m_pending;
    DPhase                                          m_phase;
    std::optional<DResult<Result>>                 m_result;
};


//==============================================================================
// 3.  AWAITING
//==============================================================================

#if D_INTERNAL_DB_ASYNC_AWAIT

// 3.1    The loop
//------------------------------------------------------------------------------
// 3.1.1
// DDbWakeup
//   class: what a loop calls, once, when what an operation waits for has
// come, with what came, as dj_db_wait. Small and copyable, for a loop to
// keep.
class DDbWakeup
{
public:
    using function_type = void (*)(void*    _context,
                                   unsigned _events) noexcept;

    DDbWakeup(
        function_type _function,
        void*         _context
    ) noexcept
        : m_function(_function),
          m_context(_context)
    {}

    void operator()(
        unsigned _events
    ) const noexcept
    {
        m_function(m_context,
                   _events);

        return;
    }

private:
    function_type m_function;
    void*         m_context;
};

NS_CONCEPTS

    // 3.1.2
    // db_event_loop
    //   concept: a program's loop, which an operation awaited waits through:
    // watch(pending, wakeup) arranges for the wakeup to be called once what
    // `pending` names has come - its socket readable or writable, or its
    // deadline passed - and returns at once.
    template<typename Loop>
    concept db_event_loop =
        requires(Loop&               _loop,
                 const dj_db_pending& _pending,
                 DDbWakeup           _wakeup)
        {
            _loop.watch(_pending,
                        _wakeup);
        };

NS_END  // concepts

// 3.2    The awaitable
//------------------------------------------------------------------------------
// 3.2.1
// DAsyncAwaitable
//   class template: an operation awaited through a loop. Ready at once for
// an operation done as it starts; otherwise the coroutine sleeps while the
// loop waits, each wakeup going on with the operation until it is done.
template<typename Result,
         typename Loop>
class DAsyncAwaitable
{
public:
    DAsyncAwaitable(
        DAsyncOperation<Result>& _operation,
        Loop&                    _loop
    ) noexcept
        : m_operation(&_operation),
          m_loop(&_loop),
          m_handle()
    {}

    bool await_ready();

    void await_suspend(
        std::coroutine_handle<> _handle
    );

    DResult<Result> await_resume();

private:
    // m_woken - the loop's wakeup: on with the operation, then the
    // coroutine woken once it is done, or the loop told to wait again
    static
    void m_woken(
        void*    _self,
        unsigned _events
    ) noexcept;

    DAsyncOperation<Result>* m_operation;
    Loop*                    m_loop;
    std::coroutine_handle<>  m_handle;
};

#endif  // D_INTERNAL_DB_ASYNC_AWAIT


//==============================================================================
// 4.  DEFINITIONS
//==============================================================================

// 4.1    The operation
//------------------------------------------------------------------------------
template<typename Result>
DAsyncOperation<Result>::DAsyncOperation() noexcept
    : m_steps(),
      m_pending(),
      m_phase(DPhase::idle),
      m_result()
{
    m_unpend();
}

template<typename Result>
DAsyncOperation<Result>::DAsyncOperation(
    std::unique_ptr<internal::async_steps<Result>> _steps
) noexcept
    : m_steps(std::move(_steps)),
      m_pending(),
      m_phase(DPhase::idle),
      m_result()
{
    m_unpend();
}

template<typename Result>
DAsyncOperation<Result>::DAsyncOperation(
    DAsyncOperation&& _other
) noexcept
    : m_steps(std::move(_other.m_steps)),
      m_pending(_other.m_pending),
      m_phase(_other.m_phase),
      m_result(std::move(_other.m_result))
{
    _other.m_phase = DPhase::idle;
    _other.m_unpend();
}

template<typename Result>
DAsyncOperation<Result>&
DAsyncOperation<Result>::operator=(
    DAsyncOperation&& _other
) noexcept
{
    // an operation assigned to itself keeps what it has
    if (this != &_other)
    {
        m_abandon();

        m_steps        = std::move(_other.m_steps);
        m_pending      = _other.m_pending;
        m_phase        = _other.m_phase;
        m_result       = std::move(_other.m_result);
        _other.m_phase = DPhase::idle;
        _other.m_unpend();
    }

    return *this;
}

template<typename Result>
DAsyncOperation<Result>::
~DAsyncOperation()
{
    m_abandon();
}

template<typename Result>
void
DAsyncOperation<Result>::start()
{
    // something to start
    if (!m_steps)
    {
        internal::broken_precondition(DPrecondition::logic_error,
                                      "DAsyncOperation start: no operation");
    }

    // and once
    if (m_phase != DPhase::idle)
    {
        internal::broken_precondition(DPrecondition::logic_error,
                                      "DAsyncOperation start: started already");
    }

    m_phase = DPhase::waiting;
    m_run(m_steps->begin(m_pending));

    return;
}

template<typename Result>
void
DAsyncOperation<Result>::resume(
    unsigned _events
)
{
    // only an operation under way goes on
    if (m_phase != DPhase::waiting)
    {
        internal::broken_precondition(DPrecondition::logic_error,
                                      "DAsyncOperation resume: not under way");
    }

    m_run(m_steps->advance(_events,
                           m_pending));

    return;
}

template<typename Result>
bool
DAsyncOperation<Result>::started() const noexcept
{
    return (m_phase != DPhase::idle);
}

template<typename Result>
bool
DAsyncOperation<Result>::done() const noexcept
{
    return ( (m_phase == DPhase::finished) ||
             (m_phase == DPhase::handed) );
}

template<typename Result>
const dj_db_pending&
DAsyncOperation<Result>::pending() const noexcept
{
    return m_pending;
}

template<typename Result>
DResult<Result>
DAsyncOperation<Result>::result()
{
    // a result kept, not yet handed over
    if (m_phase != DPhase::finished)
    {
        internal::broken_precondition(
            DPrecondition::logic_error,
            (m_phase == DPhase::handed)
                ? "DAsyncOperation result: handed over already"
                : "DAsyncOperation result: not done");
    }

    DResult<Result> handed = std::move(*m_result);

    m_phase = DPhase::handed;
    m_result.reset();

    return handed;
}

template<typename Result>
DResult<void>
DAsyncOperation<Result>::cancel()
{
    // only what is under way can be stopped
    if (m_phase == DPhase::waiting)
    {
        return m_steps->cancel();
    }

    return DResult<void>();
}

#if D_INTERNAL_DB_ASYNC_AWAIT

template<typename Result>
template<typename Loop>
auto
DAsyncOperation<Result>::on(
    Loop& _loop
)
{
    D_STATIC_ASSERT(concepts::db_event_loop<Loop>,
                    "a loop has watch(const dj_db_pending&, DDbWakeup)");

    return DAsyncAwaitable<Result, Loop>(*this,
                                         _loop);
}

#endif  // D_INTERNAL_DB_ASYNC_AWAIT

/*
DAsyncOperation::m_run
  A failure is kept, and ends the operation as success does; taking the
result can fail too, and is kept the same way. The connection is let go
either way.
*/
template<typename Result>
void
DAsyncOperation<Result>::m_run(
    DResult<bool> _stepped
) noexcept
{
    // waiting still: nothing more to do now
    if ( (_stepped) &&
         (!*_stepped) )
    {
        return;
    }

    // done: its result taken, or its failure kept
    if (_stepped)
    {
        m_result.emplace(m_steps->take());
    }
    else
    {
        m_result.emplace(internal::fail(std::move(_stepped.error())));
    }

    m_steps->ended();
    m_phase = DPhase::finished;
    m_unpend();

    return;
}

template<typename Result>
void
DAsyncOperation<Result>::m_abandon() noexcept
{
    // only an operation under way has anything to give up
    if (m_phase == DPhase::waiting)
    {
        m_steps->abandon();
        m_phase = DPhase::finished;
        m_unpend();
    }

    return;
}

template<typename Result>
void
DAsyncOperation<Result>::m_unpend() noexcept
{
    m_pending.socket     = D_DB_SOCKET_NONE;
    m_pending.events     = 0u;
    m_pending.timeout_ms = 0u;
    m_pending.deadline   = 0.0;
    m_pending.state      = 0u;

    return;
}

#if D_INTERNAL_DB_ASYNC_AWAIT

// 4.2    The awaitable
//------------------------------------------------------------------------------
/*
DAsyncAwaitable::await_ready
  The operation starts here when it has not; one done as it starts - every
SQLite operation - never sleeps.
*/
template<typename Result,
         typename Loop>
bool
DAsyncAwaitable<Result, Loop>::await_ready()
{
    // started here, unless the program started it
    if (!m_operation->started())
    {
        m_operation->start();
    }

    return m_operation->done();
}

/*
DAsyncAwaitable::await_suspend
  The loop may wake the coroutine before watch returns, which may then end
it: nothing of the awaitable is touched after watch.
*/
template<typename Result,
         typename Loop>
void
DAsyncAwaitable<Result, Loop>::await_suspend(
    std::coroutine_handle<> _handle
)
{
    m_handle = _handle;
    m_loop->watch(m_operation->pending(),
                  DDbWakeup(&m_woken,
                            this));

    return;
}

template<typename Result,
         typename Loop>
DResult<Result>
DAsyncAwaitable<Result, Loop>::await_resume()
{
    return m_operation->result();
}

/*
DAsyncAwaitable::m_woken
  resume keeps any failure of the operation's for result(). The loop's
watch is called from a function that cannot pass a failure on, so a loop
whose watch throws ends the program, as a noexcept function does.
*/
template<typename Result,
         typename Loop>
void
DAsyncAwaitable<Result, Loop>::m_woken(
    void*    _self,
    unsigned _events
) noexcept
{
    DAsyncAwaitable* const self = static_cast<DAsyncAwaitable*>(_self);

    self->m_operation->resume(_events);

    // under way still: the loop waits again
    if (!self->m_operation->done())
    {
        self->m_loop->watch(self->m_operation->pending(),
                            DDbWakeup(&m_woken,
                                      self));

        return;
    }

    self->m_handle.resume();

    return;
}

#endif  // D_INTERNAL_DB_ASYNC_AWAIT

NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_DB_DATABASE_ASYNC_HPP
