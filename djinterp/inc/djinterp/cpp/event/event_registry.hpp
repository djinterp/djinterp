/*******************************************************************************
* djinterp [event]                                            event_registry.hpp
*
*   The registry: the event system's typed subscription layer, the
* realization of the registry rho and of the dispatch and run folds. It
* wraps DEventTable with compile-time type safety: bind() checks a
* handler's compatibility with a static assertion and type-erases it into a
* verdict(void*) closure, its state S ambient, captured, and its verdict
* returned; dispatch() folds seq over one occurrence's effective word - the
* bucket's enabled entries, a disabled one acting as skip - and stops at a
* consume, the left zero, folding the word in force when the occurrence
* starts; run() folds dispatch over a homogeneous trace, the outer fold.
* It also gives the registry merge (+) and the staging operation compile(),
* which evaluates a static word once into one closed step. Every storage,
* mask and lookup operation is DEventTable's. It succeeds the former
* event_listener.hpp, whose listener_registry is DEventRegistry here.
*
*   Edits during a dispatch: a handler may bind, unbind, enable, disable,
* merge and clear while it runs, as the C core's snapshot rule allows.
* Dispatch copies the word before its first letter runs, so a letter bound
* during the occurrence waits for the next one; a letter unbound during it
* still runs, its copy kept alive until the occurrence ends; the mask is
* read as each letter is reached, and a letter unbound before its turn keeps
* the mask it had when it was unbound, as the C core's zombie does.
* compile() takes the snapshot earlier, at compile time.
*
*   In the companion note's terms: the registry rho in prod_e H_e* is
* DEventRegistry, keyed by kappa; dispatch delta_rho is dispatch<Event>, the
* inner fold of seq over mask_m(rho_e); run_rho is run<Event>(first, last),
* the outer fold over a trace; dispatch enriched with its count is
* DDispatchResult; the merge rho (+) rho' is merge(other); and staging, the
* step hat-h computed once, is compile<Event>(), a DFusedStep.
*
* HOW TO USE
* ----------
*   registry.bind<DOnResize>(handler) returns a DHandlerId;
* registry.dispatch<DOnResize>(640, 480) delivers one occurrence and
* reports how many handlers ran and the final verdict. Most callers use the
* facade, DEventDispatcher (event_dispatcher.hpp), instead.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles from C++11; below it, the
* header is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/event/event_registry.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.11
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DISPATCH AND RUN RESULTS
    ------------------------
    1.  Results
         1.  DDispatchResult
         2.  DRunResult
2.  FUSED STEP
    ----------
    1.  The step
         1.  DFusedStep
3.  EVENT REGISTRY
    --------------
    1.  The registry
         1.  DEventRegistry
*/

#ifndef DJINTERP_EVENT_REGISTRY_HPP
#define DJINTERP_EVENT_REGISTRY_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <algorithm>    // std::lower_bound
#include <cstddef>      // std::size_t
#include <functional>   // std::function
#include <memory>       // std::make_shared
#include <tuple>        // std::tuple_size
#include <type_traits>  // std::enable_if
#include <utility>      // std::forward, std::move
#include <vector>       // std::vector
// djinterp
#include "./event_table.hpp"         // DEventTable
#include "../meta/type_utility.hpp"  // clean_t


NS_DJINTERP


//==============================================================================
// 1.  DISPATCH AND RUN RESULTS
//==============================================================================

// 1.1    Results
//------------------------------------------------------------------------------
// 1.1.1
// DDispatchResult
//   struct: enriched result of dispatching one occurrence - the pair
// (count, final verdict) of the instrumentation remark. Evaluating dispatch
// in the product with (N, +) counts invoked letters; the final verdict is
// the outcome of the folded word.
struct DDispatchResult
{
    std::size_t m_invoked;
    DVerdict    m_outcome;

    /**
     * @brief True if the occurrence was consumed by one of its handlers.
     *
     * @return true if a handler consumed the occurrence.
     */
    bool consumed() const
    {
        return (m_outcome == DVerdict::consume);
    }
};

// 1.1.2
// DRunResult
//   struct: aggregate result of running a trace - the number of occurrences
// processed, the total handler invocations across them, and how many
// occurrences ended in a consume.
struct DRunResult
{
    std::size_t m_occurrences;
    std::size_t m_handlers_invoked;
    std::size_t m_consumed_count;
};


//==============================================================================
// 2.  FUSED STEP
//==============================================================================
// The staging proposition: a static word evaluated once.

// 2.1    The step
//------------------------------------------------------------------------------
// 2.1.1
// DFusedStep
//   class: a static registry word for one event type, evaluated once into a
// single closed step (hat-h). Holds a snapshot of the effective word (the
// enabled entries, in order) taken at compile() time; invoking it folds that
// word over one occurrence's payload with no table lookup and no re-reading
// of the registry. This is the loop form of the fused path: subsequent
// registry edits do not affect a DFusedStep (its binding time is compile,
// not delivery).
template<typename Event>
class DFusedStep
{
public:
    // payload_type
    //   type: the event's payload tuple A_e.
    using payload_type =
        typename event_traits<clean_t<Event>>::payload_type;

    /**
     * @brief Constructs a step over a snapshot of an event's handler word.
     *
     * @param[in] _word  the word's erased handlers, in order, moved in.
     */
    explicit
    DFusedStep(
        std::vector<std::function<DVerdict(void*)>> _word
    )
        : m_word(std::move(_word))
    {}

    /**
     * @brief Folds the snapshotted word over one occurrence built from the
     *        given arguments, stopping early on a consume. A DFusedStep is
     *        itself a handler (verdict(payload...)) and so may be invoked
     *        directly, fed to functional::transduce, or driven over a trace.
     *
     * @param[in] _args  the payload's values, forwarded.
     * @return the verdict of the folded word: pass, or consume where a handler
     *         consumed it.
     */
    template<typename... Args>
    DVerdict operator()(
        Args&&... _args
    ) const
    {
        payload_type payload(std::forward<Args>(_args)...);

        return m_fold(payload);
    }

    /**
     * @brief Folds the snapshotted word over an already-built payload tuple,
     *        stopping early on a consume. Lets a driver reuse a payload it
     *        already holds without rebuilding it.
     *
     * @param[in,out] _payload  the occurrence's payload tuple.
     * @return the verdict of the folded word.
     */
    DVerdict run_one(
        payload_type& _payload
    ) const
    {
        return m_fold(_payload);
    }

    /**
     * @brief Returns the number of handlers fused into this step.
     *
     * @return the count.
     */
    std::size_t size() const
    {
        return m_word.size();
    }

private:
    /**
     * @brief The shared fold: invoke each snapshotted letter in order over the
     *        payload, stopping on a consume (the left zero).
     *
     * @param[in,out] _payload  the occurrence's payload tuple.
     * @return the verdict of the folded word.
     */
    DVerdict m_fold(
        payload_type& _payload
    ) const
    {
        DVerdict outcome = DVerdict::pass;

        for (const auto& step : m_word)
        {
            outcome = step(static_cast<void*>(&_payload));

            // left zero: consume cuts off the remainder
            if (consumed(outcome))
            {
                break;
            }
        }

        return outcome;
    }

    std::vector<std::function<DVerdict(void*)>> m_word;
};


//==============================================================================
// 3.  EVENT REGISTRY
//==============================================================================

// 3.1    The registry
//------------------------------------------------------------------------------
// 3.1.1
// DEventRegistry
//   class: typed handler subscription manager built on top of DEventTable.
// Provides compile-time verified bind(), typed dispatch() and run(), the
// registry merge, and the staging operation compile(). All storage operations
// delegate to the underlying table. A handler may edit the registry while it
// runs: the edit reaches the next occurrence, as the banner sets out.
class DEventRegistry
{
public:
    /**
     * @brief Constructs a registry over an empty table.
     */
    DEventRegistry()
    {}

    // typed registration

    /**
     * @brief Registers a callable as a handler for Event. The callable must be
     *        invocable with the elements of the event's payload, passed as
     *        lvalues, and return void (always-pass) or a verdict. It may take
     *        one by reference and change it: the handlers after it see the
     *        change. Compatibility is verified at compile time via
     *        static_assert.
     *
     * @param[in] _fn  the callable, forwarded.
     * @return a DHandlerId handle for later management.
     */
    template<typename Event,
             typename Callable>
    DHandlerId bind(
        Callable&& _fn
    )
    {
        using payload_t = typename event_traits<clean_t<Event>>::payload_type;
        using fn_t      = clean_t<Callable>;

        // static verification that the callable is a compatible handler
        D_STATIC_ASSERT((handler_traits<fn_t, clean_t<Event>>::is_compatible),
                        "Handler must be invocable with the elements of the "
                        "event's payload, passed as lvalues, and return a "
                        "verdict, or void where "
                        "D_CFG_EVENT_HANDLER_ALLOW_VOID is 1.");

        // type-erase the callback: wrap the callable in a shared_ptr for
        // C++11-compatible capture, then cast the void* payload back to the
        // typed tuple at dispatch time and fold-invoke.
        auto fn_ptr = std::make_shared<fn_t>(
            std::forward<Callable>(_fn));

        std::function<DVerdict(void*)> callback =
            [fn_ptr](void* _raw) -> DVerdict
            {
                auto& payload = *static_cast<payload_t*>(_raw);

                return internal::apply_handler(
                                     *fn_ptr,
                                     payload,
                                     internal::make_index_sequence<
                                         std::tuple_size<payload_t>::value>{});
            };

        return m_table.insert(m_key<Event>(),
                              std::move(callback));
    }

    // typed dispatch (the inner fold)

    /**
     * @brief Evaluates the effective word for Event over one occurrence built
     *        from the given arguments: folds seq over the bucket's enabled
     *        entries, stopping early on a consume.
     *
     * @param[in] _args  the payload's values, forwarded.
     * @return the enriched (count, verdict) DDispatchResult.
     *
     * The word is the one in force when the occurrence begins: a handler
     * bound during it waits for the next one, and one unbound during it
     * still runs; the mask is read as each handler is reached, and one
     * unbound before its turn keeps the mask it had when it was unbound.
     */
    template<typename    Event,
             typename... Args>
    DDispatchResult dispatch(
        Args&&... _args
    )
    {
        using payload_t = typename event_traits<clean_t<Event>>::payload_type;

        payload_t payload(std::forward<Args>(_args)...);

        return m_dispatch_payload<Event>(payload);
    }

    // typed run (the outer fold)

    /**
     * @brief Folds dispatch over a homogeneous trace of Event occurrences. Each
     *        element of [_first, _last) must be (convertible to) the event's
     *        payload tuple; it is copied per occurrence so that handlers taking
     *        payload references mutate a per-occurrence copy rather than the
     *        source range. The general heterogeneous trace is the DEventQueue.
     *
     * @param[in] _first  the trace's first occurrence.
     * @param[in] _last   the trace's end.
     * @return the trace's occurrences, the handlers they invoked and how
     *         many a handler consumed, as a DRunResult.
     */
    template<typename Event,
             typename InputIt>
    DRunResult run(
        InputIt _first,
        InputIt _last
    )
    {
        using payload_t = typename event_traits<clean_t<Event>>::payload_type;

        DRunResult agg;
        agg.m_occurrences      = 0;
        agg.m_handlers_invoked = 0;
        agg.m_consumed_count   = 0;

        // outer fold: dispatch each occurrence of the trace in order
        for (; _first != _last; ++_first)
        {
            payload_t       payload(*_first);
            DDispatchResult r = m_dispatch_payload<Event>(payload);

            ++agg.m_occurrences;
            agg.m_handlers_invoked += r.m_invoked;

            // count the occurrences a handler consumed
            if (r.consumed())
            {
                ++agg.m_consumed_count;
            }
        }

        return agg;
    }

    // staging (the fused path)

    /**
     * @brief Evaluates the static effective word for Event once into a single
     *        closed step (hat-h). Captures a snapshot of the enabled entries
     *        (the mask applied at compile time) so that the returned DFusedStep
     *        can drive a trace as one loop, independently of later registry
     *        edits.
     *
     * @return the fused step, independent of later edits to the registry.
     */
    template<typename Event>
    DFusedStep<Event> compile() const
    {
        std::vector<std::function<DVerdict(void*)>> word;

        const auto* entries = m_table.entries_for(m_key<Event>());

        if (entries)
        {
            for (const auto& entry : *entries)
            {
                // mask applied at compile time: only enabled letters survive
                if (entry.m_enabled)
                {
                    word.push_back(entry.m_invoke);
                }
            }
        }

        return DFusedStep<Event>(std::move(word));
    }

    // delegated management

    /**
     * @brief Removes the handler identified by _id.
     *
     * @param[in] _id  the handler's id.
     * @return true if the handler was found and removed.
     */
    bool unbind(
        DHandlerId _id
    )
    {
        return m_table.remove(_id);
    }

    /**
     * @brief Enables the handler identified by _id.
     *
     * @param[in] _id  the handler's id.
     * @return true if the handler was found and enabled; false where it is
     *         not found, or was enabled already.
     */
    bool enable(
        DHandlerId _id
    )
    {
        return m_table.enable(_id);
    }

    /**
     * @brief Disables the handler identified by _id.
     *
     * @param[in] _id  the handler's id.
     * @return true if the handler was found and disabled; false where it is
     *         not found, or was disabled already.
     */
    bool disable(
        DHandlerId _id
    )
    {
        return m_table.disable(_id);
    }

    /**
     * @brief Queries whether the handler identified by _id is enabled.
     *
     * @param[in] _id  the handler's id.
     * @return true if the handler exists and is enabled.
     */
    bool is_enabled(
        DHandlerId _id
    ) const
    {
        return m_table.is_enabled(_id);
    }

    /**
     * @brief Queries whether the handler identified by _id exists.
     *
     * @param[in] _id  the handler's id.
     * @return true if a handler with that id exists.
     */
    bool contains(
        DHandlerId _id
    ) const
    {
        return m_table.contains(_id);
    }

    // registry merge

    /**
     * @brief Merges _other into this registry by pointwise concatenation,
     *        re-keying the merged handlers. Realizes rho (+) rho' (identity:
     *        the empty registry).
     *
     * @param[in] _other  the other table, registry or dispatcher, unchanged.
     * @return the number of handlers merged in.
     */
    std::size_t merge(
        const DEventRegistry& _other
    )
    {
        return m_table.merge(_other.m_table);
    }

    // typed queries

    /**
     * @brief Returns the number of handlers for a specific event type.
     *
     * @return the count.
     */
    template<typename Event>
    std::size_t handler_count_for() const
    {
        return m_table.count_for(m_key<Event>());
    }

    /**
     * @brief Returns true if at least one handler is registered for the given
     *        event type.
     *
     * @return true if a handler is registered for Event.
     */
    template<typename Event>
    bool has_handlers_for() const
    {
        return m_table.has_entries_for(m_key<Event>());
    }

    /**
     * @brief Removes all handlers for a specific event type.
     */
    template<typename Event>
    void clear_for()
    {
        m_table.clear_for(m_key<Event>());

        return;
    }

    // delegated aggregate queries

    /**
     * @brief Returns the total number of registered handlers.
     *
     * @return the count.
     */
    std::size_t handler_count() const
    {
        return m_table.total_count();
    }

    /**
     * @brief Returns the number of enabled handlers.
     *
     * @return the count.
     */
    std::size_t enabled_count() const
    {
        return m_table.enabled_count();
    }

    /**
     * @brief Returns the number of distinct event types with handlers, an
     *        event type whose last handler was unbound not among them.
     *
     * @return the count.
     */
    std::size_t type_count() const
    {
        std::size_t types = 0;
        std::size_t last  = 0;

        // the entries come event type by event type, so each change of key is
        // a type more; the table keeps the empty list of a type whose handlers
        // are gone, and shows no entry of it
        m_table.for_each_entry(
            [&types, &last](std::size_t _key,
                            const internal::DHandlerEntry&)
            {
                if ( (types == 0) ||
                     (_key != last) )
                {
                    ++types;
                }

                last = _key;
            });

        return types;
    }

    /**
     * @brief Removes all handlers from all events.
     */
    void clear()
    {
        m_table.clear();

        return;
    }

    // table access

    /**
     * @brief Returns a reference to the underlying DEventTable.
     *
     * @return the table.
     */
    DEventTable& table()
    {
        return m_table;
    }

    /**
     * @brief Returns a const reference to the underlying DEventTable.
     *
     * @return the table.
     */
    const DEventTable& table() const
    {
        return m_table;
    }

private:
    /**
     * @brief Returns the canonical erasure key (kappa) for Event, normalized
     *        through clean_t so bind, dispatch, and queries always agree.
     *
     * @return the key.
     */
    template<typename Event>
    static
    std::size_t m_key()
    {
        return internal::type_key<clean_t<Event>>();
    }

    /**
     * @brief Whether a letter of a word copied when an occurrence began runs
     *        when it is reached: by its mask now while it is still bound, and
     *        once it is unbound by the mask it had when it was unbound, which
     *        the table keeps while the occurrence runs.
     *
     * @param[in] _key     the event's key, kappa.
     * @param[in] _letter  the letter, from the copied word.
     * @return true if the letter runs.
     */
    bool m_letter_on(
        std::size_t                    _key,
        const internal::DHandlerEntry& _letter
    ) const
    {
        const auto* entries = m_table.entries_for(_key);

        // still bound: ids rise in bind order, so a binary search finds it
        if (entries)
        {
            const auto it = std::lower_bound(
                entries->begin(),
                entries->end(),
                _letter.m_id.m_value,
                [](const internal::DHandlerEntry& _entry,
                   re_std::uint64_t               _id)
                {
                    return (_entry.m_id.m_value < _id);
                });

            if ( (it != entries->end()) &&
                 (it->m_id == _letter.m_id) )
            {
                return it->m_enabled;
            }
        }

        // unbound during the occurrence: its mask then, which a disable before
        // the unbind may have turned off
        return m_table.departed_enabled(_letter.m_id,
                                        _letter.m_enabled);
    }

    /**
     * @brief Folds the effective word for Event over an already-built payload
     *        tuple: enabled entries are invoked in order; disabled entries are
     *        masked out (act as skip); a consume cuts off the remainder.
     *
     * @param[in,out] _payload  the occurrence's payload tuple.
     * @return the count of handlers invoked and the final verdict.
     *
     * The bucket is copied before the first letter runs, so the fold walks
     * the word in force when the occurrence began, whatever its handlers do
     * to the table: a letter bound meanwhile is not in the copy, and one
     * unbound meanwhile runs from it. The copy also keeps each callable alive
     * while it runs, though it unbinds itself.
     */
    template<typename Event>
    DDispatchResult m_dispatch_payload(
        typename event_traits<clean_t<Event>>::payload_type& _payload
    )
    {
        DDispatchResult result;
        result.m_invoked = 0;
        result.m_outcome = DVerdict::pass;

        const std::size_t key     = m_key<Event>();
        const auto*       entries = m_table.entries_for(key);

        // no handler is bound for this event
        if ( (!entries) ||
             (entries->empty()) )
        {
            return result;
        }

        // the word in force when the occurrence begins, copied: no edit a
        // handler makes reaches what is being folded
        const std::vector<internal::DHandlerEntry> word(*entries);

        // the table keeps the mask of a letter unbound while this runs
        const DEventTableWatch watch(m_table);

        // inner fold: seq over the word's enabled letters
        for (const auto& letter : word)
        {
            if (m_letter_on(key,
                            letter))
            {
                result.m_outcome =
                    letter.m_invoke(static_cast<void*>(&_payload));
                ++result.m_invoked;

                // left zero: consume cuts off the remainder for this
                // occurrence
                if (consumed(result.m_outcome))
                {
                    break;
                }
            }
        }

        return result;
    }

    DEventTable m_table;
};

NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_EVENT_REGISTRY_HPP
