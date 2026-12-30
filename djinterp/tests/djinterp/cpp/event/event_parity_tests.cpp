/*******************************************************************************
* djinterp [event]                                        event_parity_tests.cpp
*
*   C's event core against C++'s, step by step. Neither is made from the other:
* each has its own table, registry, queue and dispatcher, and the two are to do
* the same. A random script of calls is run on a dj_event_dispatcher and on a
* DEventDispatcher side by side, and after each call the two must have called
* the same handlers in the same order with the same payloads, given the same
* results, and hold the same counts, masks and handlers.
*   A handler decides from its number and from how often it has been called what
* it does besides: bind, unbind, enable, disable, fire or queue, while either
* side is calling it. Both sides' handlers decide alike as long as they are
* called alike, so the first difference is the one that is reported.
*   In four things the two are not alike, and each side says so of itself. Three
* are while a queue is being processed: what clearing the queue leaves, what is
* still pending, and what a process() inside the first does. The fourth is an
* event whose last handler was unbound: C no longer counts it among the events
* with a handler, and C++ does until it is cleared. tests_event_parity_apart and
* tests_event_parity_keys hold each side to what it does, and the scripts keep
* clear of the four.
*   A handler's state may edit the table as it is let go: C's in its free hook,
* C++'s in its destructor. Outside a dispatch the two are to leave the table
* alike. When a state goes during one they do not: C lets go of what was unbound
* when the outermost dispatch ends, and C++ of each when nothing holds it.
*   C's headers give both languages a few inline functions, which C++ can
* evaluate as it compiles from C++14 on; tests_event_parity_constants does.
*   In DTest's C face, built at C++11, C++17 and C++23.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/cpp/event/event_parity_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
#include <cstdio>   // std::printf
#include <cstdlib>  // std::free, std::malloc
#include <deque>    // std::deque
#include <memory>   // std::make_shared, std::shared_ptr
#include <random>   // std::mt19937
#include <string>   // std::string
#include <tuple>    // std::tuple
#include <vector>   // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/c/event/event.h"              // C's face
#include "../../../../inc/djinterp/cpp/event/event.hpp"          // C++'s
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


// D_PARITY_CONSTANT
//   macro: declares what C++ is to evaluate as it compiles: constexpr where
// C's inline functions are, from C++14 on; const below, and in a build whose
// constexpr is stripped.
// D_PARITY_CHECK
//   macro: requires a condition as the program compiles where those functions
// are constexpr, and as it runs everywhere.
#if ( (D_ENV_LANG_IS_CPP14_OR_HIGHER) &&                                      \
      (!D_INTERNAL_QUAL_STRIP_CONSTEXPR) )
    #define D_PARITY_CONSTANT  static constexpr
    #define D_PARITY_CHECK(condition_)                                         \
        do                                                                     \
        {                                                                      \
            D_STATIC_ASSERT(condition_,                                        \
                            "C's inline function, as a constant");             \
            D_TEST_REQUIRE(condition_);                                        \
        } while (0)
#else
    #define D_PARITY_CONSTANT  static const
    #define D_PARITY_CHECK(condition_)  D_TEST_REQUIRE(condition_)
#endif

NS_DJINTERP
NS_TESTING

namespace
{
    // always_consume
    //   function: a step that consumes, whatever it is given.
    D_CONSTEXPR_INLINE
    int32_t
    always_consume(
        void*,
        void*
    )
    {
        return D_VERDICT_CONSUME;
    }

    // the steps the checks look at, whose addresses are constants
    D_PARITY_CONSTANT struct dj_event_step PARITY_SKIP =
        d_event_step_skip();
    D_PARITY_CONSTANT struct dj_event_step PARITY_TAKING =
        d_event_step_make(&always_consume,
                          D_NULLPTR);

    // the events, each with a payload of its own
    D_EVENT(DOnNumber, "parity.number", int);
    D_EVENT(DOnPair,   "parity.pair",   int, int);
    D_EVENT(DOnWide,   "parity.wide",   double, int);
    D_EVENT_EMPTY(DOnNothing, "parity.nothing");

    // the same payloads as C has them, a block each
    struct number_block  { int a; };
    struct pair_block    { int a; int b; };
    struct wide_block    { double a; int b; };

    enum
    {
        EVENT_COUNT = 4,

        // how deep a handler may fire from a handler, and how many calls one
        // step of a script may lead to
        DEPTH_MAX   = 3,
        CALLS_MAX   = 60,

        // what a handler's state does as it is let go: nothing; unbind or
        // disable others, whose states do as much; or bind, unbind, enable or
        // disable one
        GO_QUIETLY  = 0,
        GO_TAKING   = 1,
        GO_CHANGING = 2
    };

    // DCall
    //   struct: one call of a handler, as either side made it.
    struct DCall
    {
        unsigned handler;
        int      event;
        int      a;
        int      b;

        bool
        operator==(
            const DCall& _other
        ) const
        {
            return ( (handler == _other.handler)  &&
                     (event == _other.event)      &&
                     (a == _other.a)              &&
                     (b == _other.b) );
        }
    };

    // DAnswer
    //   struct: what a call on a dispatcher gave, as numbers.
    struct DAnswer
    {
        std::size_t first;
        std::size_t second;
        std::size_t third;

        bool
        operator==(
            const DAnswer& _other
        ) const
        {
            return ( (first == _other.first)    &&
                     (second == _other.second)  &&
                     (third == _other.third) );
        }
    };

    DAnswer
    answer(
        std::size_t _first,
        std::size_t _second = 0u,
        std::size_t _third  = 0u
    )
    {
        DAnswer out;

        out.first  = _first;
        out.second = _second;
        out.third  = _third;

        return out;
    }

    // mix
    //   function: a number made from two others, the same on both sides.
    unsigned
    mix(
        unsigned _a,
        unsigned _b
    )
    {
        unsigned x = (_a * 2654435761u) ^ (_b * 40503u + 0x9E3779B9u);

        x ^= (x >> 15);
        x *= 2246822519u;
        x ^= (x >> 13);

        return x;
    }

    // DSide
    //   class: one side of the comparison. What a handler does is here, since
    // it is the same for both; what a dispatcher does is each side's own.
    class DSide
    {
    public:
        explicit
        DSide(
            unsigned _seed,
            unsigned _acts
        )
            : live(0)
            , left(D_NULLPTR)
            , going(GO_QUIETLY)
            , m_seed(_seed)
            , m_acts(_acts)
            , m_depth(0)
            , m_processing(false)
        {}

        virtual
        ~DSide()
        {
            if (left)
            {
                *left = live;
            }
        }

        virtual void     bind(int _event, unsigned _handler) = 0;
        virtual DAnswer  unbind(std::size_t _which) = 0;
        virtual DAnswer  enable(std::size_t _which) = 0;
        virtual DAnswer  disable(std::size_t _which) = 0;
        virtual bool     is_enabled(std::size_t _which) const = 0;
        virtual bool     contains(std::size_t _which) const = 0;
        virtual DAnswer  fire(int _event, int _a, int _b) = 0;
        virtual void     queue(int _event, int _a, int _b) = 0;
        virtual DAnswer  process(std::size_t _max) = 0;
        virtual DAnswer  process_all() = 0;
        virtual DAnswer  run(int _event, const std::vector<int>& _trace) = 0;
        virtual void     compile(int _event) = 0;
        virtual DAnswer  run_compiled(int _a, int _b) = 0;
        virtual void     clear() = 0;
        virtual void     clear_for(int _event) = 0;
        virtual void     clear_queue() = 0;
        virtual DAnswer  counts() const = 0;
        virtual std::size_t count_for(int _event) const = 0;
        virtual std::size_t key_count() const = 0;

        // the most handlers any one event has
        virtual std::size_t longest() const = 0;

        // process_queue
        //   method: process(), and what is known of it while it runs. A max of
        // -1 is process_all().
        DAnswer
        process_queue(
            int _max
        )
        {
            const bool before = m_processing;

            m_processing = true;

            const DAnswer out = (_max < 0)
                                    ? process_all()
                                    : process(static_cast<std::size_t>(_max));

            m_processing = before;

            return out;
        }

        // called
        //   method: a handler was called: put it on record, do what it does
        // besides, and say whether it consumes.
        bool
        called(
            unsigned _handler,
            int      _event,
            int      _a,
            int      _b
        )
        {
            DCall call;

            call.handler = _handler;
            call.event   = _event;
            call.a       = _a;
            call.b       = _b;
            log.push_back(call);

            if (m_times.size() <= _handler)
            {
                m_times.resize(_handler + 1u, 0u);
            }

            const unsigned turn = m_times[_handler]++;
            const unsigned what = mix(m_seed + _handler, turn);

            // one call in m_acts does something besides
            if ( (m_acts > 0u)            &&
                 ((what % m_acts) == 0u)  &&
                 (log.size() < CALLS_MAX) )
            {
                act(what / m_acts);
            }

            return ((what >> 24) % 11u) == 0u;
        }

        // let_go
        //   method: a handler's state was let go. What it does then is told by
        // the handler's number, and leaves the same whichever of several states
        // goes first; GO_CHANGING does not, and is for one at a time.
        void
        let_go(
            unsigned _handler
        )
        {
            --live;

            if (going == GO_QUIETLY)
            {
                return;
            }

            const unsigned    what  = mix(m_seed + 77u, _handler);
            const int         event = static_cast<int>((what >> 4) %
                                                       EVENT_COUNT);
            const std::size_t which = (what >> 9) % (bound() + 1u);

            switch (what % 8u)
            {
                case 0u:
                case 1u:
                    unbind(which);
                    break;
                case 2u:
                    disable(which);
                    break;
                case 3u:
                    if (going == GO_TAKING)
                    {
                        clear_for(event);
                    }
                    else
                    {
                        bind(event, 1000u + static_cast<unsigned>(bound()));
                    }
                    break;
                case 4u:
                    // seldom, or nothing would be left to compare
                    if ( (going == GO_TAKING) && (((what >> 20) % 4u) == 0u) )
                    {
                        clear();
                    }
                    else if (going == GO_CHANGING)
                    {
                        enable(which);
                    }
                    break;
                default:
                    break;
            }

            return;
        }

        // the calls so far, and how many handlers' states are alive
        std::vector<DCall> log;
        long               live;

        // where to write how many states outlived the side, and which GO_* its
        // states do
        long* left;
        int   going;

        // how many handlers were ever bound
        virtual std::size_t bound() const = 0;

    private:
        void
        act(
            unsigned _what
        )
        {
            const int         event = static_cast<int>((_what >> 4) %
                                                       EVENT_COUNT);
            const int         value = static_cast<int>((_what >> 7) % 100u);
            const std::size_t which = (bound() == 0u)
                                          ? 0u
                                          : ((_what >> 9) % bound());

            switch (_what % 14u)
            {
                case 0u:
                    bind(event, 1000u + static_cast<unsigned>(bound()));
                    break;
                case 1u:
                    unbind(which);
                    break;
                case 2u:
                    disable(which);
                    break;
                case 3u:
                    enable(which);
                    break;
                case 4u:
                case 5u:
                    // a fire from a handler, no deeper than DEPTH_MAX
                    if (m_depth < DEPTH_MAX)
                    {
                        ++m_depth;
                        fire(event, value, value + 1);
                        --m_depth;
                    }
                    break;
                case 6u:
                case 7u:
                    queue(event, value, value + 2);
                    break;
                case 8u:
                    clear_for(event);
                    break;
                case 9u:
                    clear();
                    break;
                case 10u:
                    // while the queue is processed the two differ here, as
                    // tests_event_parity_apart has it
                    if (!m_processing)
                    {
                        clear_queue();
                    }
                    break;
                case 11u:
                    if (!m_processing)
                    {
                        note(process_queue(value % 3));
                    }
                    break;
                default:
                    // what a handler sees when it asks
                    note(counts());
                    break;
            }

            return;
        }

        // note
        //   method: puts what a handler was told on record, as a call of none.
        void
        note(
            const DAnswer& _told
        )
        {
            DCall call;

            call.handler = 999999u;
            call.event   = static_cast<int>(_told.first);
            call.a       = static_cast<int>(_told.second);
            call.b       = (m_processing) ? 0 : static_cast<int>(_told.third);
            log.push_back(call);

            return;
        }

        unsigned              m_seed;
        unsigned              m_acts;
        int                   m_depth;
        bool                  m_processing;
        std::vector<unsigned> m_times;
    };

    // c_state
    //   struct: what C's handler is given back when it is called.
    struct c_state
    {
        DSide*   side;
        unsigned handler;
        int      event;
    };

    extern "C"
    int32_t
    parity_c_step(
        void* _payload,
        void* _state
    )
    {
        // by value: the handler may unbind itself, and C frees the state then
        const c_state state = *static_cast<c_state*>(_state);
        int           a     = 0;
        int           b     = 0;

        if (state.event == 0)
        {
            a = static_cast<number_block*>(_payload)->a;
        }
        else if (state.event == 1)
        {
            a = static_cast<pair_block*>(_payload)->a;
            b = static_cast<pair_block*>(_payload)->b;
        }
        else if (state.event == 2)
        {
            a = static_cast<int>(static_cast<wide_block*>(_payload)->a);
            b = static_cast<wide_block*>(_payload)->b;
        }

        return state.side->called(state.handler, state.event, a, b)
                   ? static_cast<int32_t>(D_VERDICT_CONSUME)
                   : static_cast<int32_t>(D_VERDICT_PASS);
    }

    extern "C"
    void
    parity_c_free(
        void* _state
    )
    {
        const c_state state = *static_cast<c_state*>(_state);

        std::free(_state);
        state.side->let_go(state.handler);

        return;
    }

    // DCSide
    //   class: C's side.
    class DCSide : public DSide
    {
    public:
        DCSide(
            unsigned _seed,
            unsigned _acts,
            bool     _owns
        )
            : DSide(_seed, _acts)
            , m_owns(_owns)
        {
            d_event_dispatcher_init(&m_events, 0u, 0u, 0u, 0u);
            m_word.steps = D_NULLPTR;
            m_word.count = 0u;
            m_has_word   = false;
            m_word_event = 0;
        }

        ~DCSide()
        {
            drop_word();
            d_event_dispatcher_dispose(&m_events);
        }

        void
        bind(
            int      _event,
            unsigned _handler
        ) override
        {
            dj_handler_id id = D_HANDLER_ID_NULL;
            c_state*      state;

            if (m_owns)
            {
                state = static_cast<c_state*>(std::malloc(sizeof(c_state)));
                ++live;
            }
            else
            {
                m_states.push_back(c_state());
                state = &m_states.back();
            }

            state->side    = this;
            state->handler = _handler;
            state->event   = _event;

            d_event_dispatcher_bind(&m_events,
                                    key(_event),
                                    d_event_step_make(&parity_c_step, state),
                                    m_owns ? &parity_c_free : D_NULLPTR,
                                    &id);
            m_ids.push_back(id);

            return;
        }

        DAnswer
        unbind(
            std::size_t _which
        ) override
        {
            return answer(d_event_dispatcher_unbind(&m_events, id(_which)) ==
                          D_EVENT_OK);
        }

        DAnswer
        enable(
            std::size_t _which
        ) override
        {
            return answer(d_event_dispatcher_enable(&m_events, id(_which)) ==
                          D_EVENT_OK);
        }

        DAnswer
        disable(
            std::size_t _which
        ) override
        {
            return answer(d_event_dispatcher_disable(&m_events, id(_which)) ==
                          D_EVENT_OK);
        }

        bool
        is_enabled(
            std::size_t _which
        ) const override
        {
            return d_event_dispatcher_is_enabled(&m_events, id(_which));
        }

        bool
        contains(
            std::size_t _which
        ) const override
        {
            return d_event_dispatcher_contains(&m_events, id(_which));
        }

        DAnswer
        fire(
            int _event,
            int _a,
            int _b
        ) override
        {
            DBlock block;
            const struct dj_dispatch_result result =
                d_event_dispatcher_fire(&m_events,
                                        key(_event),
                                        block.set(_event, _a, _b));

            return answer(result.invoked,
                          d_dispatch_result_consumed(&result) ? 1u : 0u);
        }

        void
        queue(
            int _event,
            int _a,
            int _b
        ) override
        {
            DBlock block;
            void*  data = block.set(_event, _a, _b);

            d_event_dispatcher_queue(&m_events,
                                     key(_event),
                                     d_event_payload_make(data,
                                                          block.size,
                                                          block.arity));

            return;
        }

        DAnswer
        process(
            std::size_t _max
        ) override
        {
            return answer(d_event_dispatcher_process(&m_events,
                                                     _max,
                                                     D_NULLPTR));
        }

        DAnswer
        process_all() override
        {
            return answer(d_event_dispatcher_process_all(&m_events,
                                                         D_NULLPTR));
        }

        DAnswer
        run(
            int                     _event,
            const std::vector<int>& _trace
        ) override
        {
            std::vector<number_block> numbers(_trace.size());
            std::vector<pair_block>   pairs(_trace.size());
            std::vector<wide_block>   wides(_trace.size());
            void*                     first  = D_NULLPTR;
            std::size_t               stride = 0u;

            for (std::size_t i = 0; i < _trace.size(); ++i)
            {
                numbers[i].a = _trace[i];
                pairs[i].a   = _trace[i];
                pairs[i].b   = _trace[i] + 1;
                wides[i].a   = _trace[i];
                wides[i].b   = _trace[i] + 1;
            }

            if ( (_event == 0) && (!_trace.empty()) )
            {
                first  = &numbers[0];
                stride = sizeof(number_block);
            }
            else if ( (_event == 1) && (!_trace.empty()) )
            {
                first  = &pairs[0];
                stride = sizeof(pair_block);
            }
            else if ( (_event == 2) && (!_trace.empty()) )
            {
                first  = &wides[0];
                stride = sizeof(wide_block);
            }

            const struct dj_run_result result =
                d_event_dispatcher_run(&m_events,
                                       key(_event),
                                       first,
                                       stride,
                                       _trace.size());

            return answer(result.occurrences,
                          result.handlers_invoked,
                          result.consumed_count);
        }

        void
        compile(
            int _event
        ) override
        {
            drop_word();
            m_has_word   = (d_event_dispatcher_compile(&m_events,
                                                       key(_event),
                                                       &m_word) == D_EVENT_OK);
            m_word_event = _event;

            return;
        }

        DAnswer
        run_compiled(
            int _a,
            int _b
        ) override
        {
            DBlock        block;
            const int32_t verdict =
                d_event_word_run_one(&m_word,
                                     block.set(m_word_event, _a, _b),
                                     D_NULLPTR);

            return answer(d_event_word_size(&m_word),
                          d_verdict_consumed(verdict) ? 1u : 0u);
        }

        void
        clear() override
        {
            d_event_table_clear(d_event_registry_table(&m_events.registry));

            return;
        }

        void
        clear_for(
            int _event
        ) override
        {
            d_event_table_clear_key(d_event_registry_table(&m_events.registry),
                                    key(_event));

            return;
        }

        void
        clear_queue() override
        {
            d_event_queue_clear(&m_events.queue);

            return;
        }

        DAnswer
        counts() const override
        {
            return answer(d_event_dispatcher_handler_count(&m_events),
                          d_event_dispatcher_enabled_count(&m_events),
                          d_event_dispatcher_pending(&m_events));
        }

        std::size_t
        count_for(
            int _event
        ) const override
        {
            return d_event_dispatcher_handler_count_for(&m_events, key(_event));
        }

        std::size_t
        key_count() const override
        {
            return d_event_table_key_count(
                d_event_registry_table_const(&m_events.registry));
        }

        std::size_t
        longest() const override
        {
            return d_event_table_get_stats(d_event_registry_table_const(
                &m_events.registry)).max_entries_per_key;
        }

        std::size_t
        bound() const override
        {
            return m_ids.size();
        }

        // merge
        //   method: takes another's handlers in, and their numbers with them.
        std::size_t
        merge(
            const DCSide& _other
        )
        {
            std::size_t merged = 0u;

            d_event_dispatcher_merge(&m_events, &_other.m_events, &merged);

            return merged;
        }

    private:
        // DBlock
        //   struct: room for any payload, and which of them it holds.
        struct DBlock
        {
            number_block  number;
            pair_block    pair;
            wide_block    wide;
            std::size_t   size;
            uint32_t      arity;

            void*
            set(
                int _event,
                int _a,
                int _b
            )
            {
                number.a = _a;
                pair.a   = _a;
                pair.b   = _b;
                wide.a   = _a;
                wide.b   = _b;
                size     = 0u;
                arity    = 0u;

                if (_event == 0)
                {
                    size  = sizeof(number);
                    arity = 1u;

                    return &number;
                }

                if (_event == 1)
                {
                    size  = sizeof(pair);
                    arity = 2u;

                    return &pair;
                }

                if (_event == 2)
                {
                    size  = sizeof(wide);
                    arity = 2u;

                    return &wide;
                }

                return D_NULLPTR;
            }
        };

        static dj_event_key
        key(
            int _event
        )
        {
            static const char* const NAMES[EVENT_COUNT] =
            {
                "parity.number", "parity.pair", "parity.wide", "parity.nothing"
            };

            return d_event_key_of_name(NAMES[_event]);
        }

        dj_handler_id
        id(
            std::size_t _which
        ) const
        {
            // one past the last: an id that was never given
            return (_which < m_ids.size()) ? m_ids[_which]
                                           : static_cast<dj_handler_id>(999999);
        }

        void
        drop_word()
        {
            if (m_has_word)
            {
                d_event_word_dispose(&m_word);
            }

            m_has_word = false;

            return;
        }

        struct dj_event_dispatcher m_events;
        struct dj_event_word       m_word;
        bool                       m_has_word;
        int                        m_word_event;
        bool                       m_owns;
        std::vector<dj_handler_id> m_ids;
        std::deque<c_state>        m_states;
    };

    // DToken
    //   class: counts the copies of a handler that are alive as one state, as C
    // counts a state once however often its step is copied.
    class DToken
    {
    public:
        explicit
        DToken(
            DSide*   _side,
            unsigned _handler
        )
            : m_side(_side)
            , m_handler(_handler)
        {
            ++m_side->live;
        }

        ~DToken()
        {
            m_side->let_go(m_handler);
        }

    private:
        DToken(const DToken&);
        DToken& operator=(const DToken&);

        DSide*   m_side;
        unsigned m_handler;
    };

    // DHandler
    //   struct: C++'s handler, called with any of the payloads.
    struct DHandler
    {
        DSide*                  side;
        unsigned                handler;
        int                     event;
        std::shared_ptr<DToken> token;

        DVerdict
        operator()() const
        {
            return give(0, 0);
        }

        DVerdict
        operator()(
            int _a
        ) const
        {
            return give(_a, 0);
        }

        DVerdict
        operator()(
            int _a,
            int _b
        ) const
        {
            return give(_a, _b);
        }

        DVerdict
        operator()(
            double _a,
            int    _b
        ) const
        {
            return give(static_cast<int>(_a), _b);
        }

        DVerdict
        give(
            int _a,
            int _b
        ) const
        {
            return side->called(handler, event, _a, _b) ? DVerdict::consume
                                                        : DVerdict::pass;
        }
    };

    // DCppSide
    //   class: C++'s side.
    class DCppSide : public DSide
    {
    public:
        DCppSide(
            unsigned _seed,
            unsigned _acts
        )
            : DSide(_seed, _acts)
            , m_numbers(m_events.compile<DOnNumber>())
            , m_pairs(m_events.compile<DOnPair>())
            , m_wides(m_events.compile<DOnWide>())
            , m_nothings(m_events.compile<DOnNothing>())
            , m_word_event(0)
        {}

        void
        bind(
            int      _event,
            unsigned _handler
        ) override
        {
            DHandler handler;

            handler.side    = this;
            handler.handler = _handler;
            handler.event   = _event;
            handler.token   = std::make_shared<DToken>(this, _handler);

            switch (_event)
            {
                case 0:
                    m_ids.push_back(m_events.bind<DOnNumber>(handler));
                    break;
                case 1:
                    m_ids.push_back(m_events.bind<DOnPair>(handler));
                    break;
                case 2:
                    m_ids.push_back(m_events.bind<DOnWide>(handler));
                    break;
                default:
                    m_ids.push_back(m_events.bind<DOnNothing>(handler));
                    break;
            }

            return;
        }

        DAnswer
        unbind(
            std::size_t _which
        ) override
        {
            return answer(m_events.unbind(id(_which)));
        }

        DAnswer
        enable(
            std::size_t _which
        ) override
        {
            return answer(m_events.enable(id(_which)));
        }

        DAnswer
        disable(
            std::size_t _which
        ) override
        {
            return answer(m_events.disable(id(_which)));
        }

        bool
        is_enabled(
            std::size_t _which
        ) const override
        {
            return m_events.is_enabled(id(_which));
        }

        bool
        contains(
            std::size_t _which
        ) const override
        {
            return m_events.contains(id(_which));
        }

        DAnswer
        fire(
            int _event,
            int _a,
            int _b
        ) override
        {
            DDispatchResult result;

            switch (_event)
            {
                case 0:
                    result = m_events.fire<DOnNumber>(_a);
                    break;
                case 1:
                    result = m_events.fire<DOnPair>(_a, _b);
                    break;
                case 2:
                    result = m_events.fire<DOnWide>(static_cast<double>(_a),
                                                    _b);
                    break;
                default:
                    result = m_events.fire<DOnNothing>();
                    break;
            }

            return answer(result.m_invoked, result.consumed() ? 1u : 0u);
        }

        void
        queue(
            int _event,
            int _a,
            int _b
        ) override
        {
            switch (_event)
            {
                case 0:
                    m_events.queue<DOnNumber>(_a);
                    break;
                case 1:
                    m_events.queue<DOnPair>(_a, _b);
                    break;
                case 2:
                    m_events.queue<DOnWide>(static_cast<double>(_a), _b);
                    break;
                default:
                    m_events.queue<DOnNothing>();
                    break;
            }

            return;
        }

        DAnswer
        process(
            std::size_t _max
        ) override
        {
            return answer(m_events.process(_max));
        }

        DAnswer
        process_all() override
        {
            return answer(m_events.process_all());
        }

        DAnswer
        run(
            int                     _event,
            const std::vector<int>& _trace
        ) override
        {
            std::vector<std::tuple<int> >         numbers;
            std::vector<std::tuple<int, int> >    pairs;
            std::vector<std::tuple<double, int> > wides;
            std::vector<std::tuple<> >            nothings;
            DRunResult                            result;

            for (std::size_t i = 0; i < _trace.size(); ++i)
            {
                numbers.push_back(std::make_tuple(_trace[i]));
                pairs.push_back(std::make_tuple(_trace[i], _trace[i] + 1));
                wides.push_back(std::make_tuple(
                    static_cast<double>(_trace[i]), _trace[i] + 1));
                nothings.push_back(std::tuple<>());
            }

            switch (_event)
            {
                case 0:
                    result = m_events.run<DOnNumber>(numbers.begin(),
                                                     numbers.end());
                    break;
                case 1:
                    result = m_events.run<DOnPair>(pairs.begin(), pairs.end());
                    break;
                case 2:
                    result = m_events.run<DOnWide>(wides.begin(), wides.end());
                    break;
                default:
                    result = m_events.run<DOnNothing>(nothings.begin(),
                                                      nothings.end());
                    break;
            }

            return answer(result.m_occurrences,
                          result.m_handlers_invoked,
                          result.m_consumed_count);
        }

        void
        compile(
            int _event
        ) override
        {
            m_word_event = _event;

            switch (_event)
            {
                case 0:
                    m_numbers = m_events.compile<DOnNumber>();
                    break;
                case 1:
                    m_pairs = m_events.compile<DOnPair>();
                    break;
                case 2:
                    m_wides = m_events.compile<DOnWide>();
                    break;
                default:
                    m_nothings = m_events.compile<DOnNothing>();
                    break;
            }

            return;
        }

        DAnswer
        run_compiled(
            int _a,
            int _b
        ) override
        {
            switch (m_word_event)
            {
                case 0:
                    return given(m_numbers.size(), m_numbers(_a));
                case 1:
                    return given(m_pairs.size(), m_pairs(_a, _b));
                case 2:
                    return given(m_wides.size(),
                                 m_wides(static_cast<double>(_a), _b));
                default:
                    return given(m_nothings.size(), m_nothings());
            }
        }

        void
        clear() override
        {
            m_events.registry().clear();

            return;
        }

        void
        clear_for(
            int _event
        ) override
        {
            switch (_event)
            {
                case 0:
                    m_events.registry().clear_for<DOnNumber>();
                    break;
                case 1:
                    m_events.registry().clear_for<DOnPair>();
                    break;
                case 2:
                    m_events.registry().clear_for<DOnWide>();
                    break;
                default:
                    m_events.registry().clear_for<DOnNothing>();
                    break;
            }

            return;
        }

        void
        clear_queue() override
        {
            m_events.events().clear();

            return;
        }

        DAnswer
        counts() const override
        {
            return answer(m_events.handler_count(),
                          m_events.enabled_count(),
                          m_events.pending_events());
        }

        std::size_t
        count_for(
            int _event
        ) const override
        {
            switch (_event)
            {
                case 0:
                    return m_events.handler_count_for<DOnNumber>();
                case 1:
                    return m_events.handler_count_for<DOnPair>();
                case 2:
                    return m_events.handler_count_for<DOnWide>();
                default:
                    return m_events.handler_count_for<DOnNothing>();
            }
        }

        std::size_t
        key_count() const override
        {
            return m_events.registry().type_count();
        }

        std::size_t
        longest() const override
        {
            return m_events.table().get_stats().m_max_entries_per_type;
        }

        std::size_t
        bound() const override
        {
            return m_ids.size();
        }

        std::size_t
        merge(
            const DCppSide& _other
        )
        {
            return m_events.merge(_other.m_events);
        }

    private:
        static DAnswer
        given(
            std::size_t _size,
            DVerdict    _verdict
        )
        {
            return answer(_size, consumed(_verdict) ? 1u : 0u);
        }

        DHandlerId
        id(
            std::size_t _which
        ) const
        {
            DHandlerId out = DHandlerId::null();

            out.m_value = 999999u;

            return (_which < m_ids.size()) ? m_ids[_which] : out;
        }

        // before the dispatcher: a state it lets go may ask for an id
        std::vector<DHandlerId> m_ids;
        DEventDispatcher        m_events;
        DFusedStep<DOnNumber>   m_numbers;
        DFusedStep<DOnPair>     m_pairs;
        DFusedStep<DOnWide>     m_wides;
        DFusedStep<DOnNothing>  m_nothings;
        int                     m_word_event;
    };

    // same
    //   function: whether two sides hold the same and have done the same; where
    // not, what differs is printed.
    bool
    same(
        const DSide& _c,
        const DSide& _cpp,
        const char*  _after,
        unsigned     _seed,
        unsigned     _step
    )
    {
        const char* what = D_NULLPTR;

        if (!(_c.log == _cpp.log))
        {
            what = "the calls";
        }
        else if (!(_c.counts() == _cpp.counts()))
        {
            what = "the counts of handlers, enabled ones and queued events";
        }
        else if (_c.longest() != _cpp.longest())
        {
            what = "the most handlers an event has";
        }
        else if (_c.bound() != _cpp.bound())
        {
            what = "the number of handlers ever bound";
        }

        for (int event = 0; (!what) && (event < EVENT_COUNT); ++event)
        {
            if (_c.count_for(event) != _cpp.count_for(event))
            {
                what = "the handlers of one event";
            }
        }

        for (std::size_t i = 0; (!what) && (i <= _c.bound()); ++i)
        {
            if ( (_c.contains(i) != _cpp.contains(i)) ||
                 (_c.is_enabled(i) != _cpp.is_enabled(i)) )
            {
                what = "whether a handler is bound or enabled";
            }
        }

        if (what)
        {
            std::printf("  seed %u, step %u, after %s: %s differ\n",
                        _seed, _step, _after, what);

            std::size_t i = 0;

            while ( (i < _c.log.size())    &&
                    (i < _cpp.log.size())  &&
                    (_c.log[i] == _cpp.log[i]) )
            {
                ++i;
            }

            std::printf("  C made %lu calls and C++ %lu, the first %lu alike\n",
                        static_cast<unsigned long>(_c.log.size()),
                        static_cast<unsigned long>(_cpp.log.size()),
                        static_cast<unsigned long>(i));
        }

        return (what == D_NULLPTR);
    }

    // script
    //   function: runs one random script on both sides; whether they agreed
    // throughout.
    bool
    script(
        unsigned _seed,
        unsigned _steps,
        unsigned _acts,
        bool     _owns
    )
    {
        DCSide           c(_seed, _acts, _owns);
        DCppSide         cpp(_seed, _acts);
        std::mt19937     random(_seed);
        std::vector<int> trace;
        const char*      after = "";
        bool             compiled = false;

        for (unsigned step = 0; step < _steps; ++step)
        {
            const int         event = static_cast<int>(random() % EVENT_COUNT);
            const int         value = static_cast<int>(random() % 1000u);
            const std::size_t which = random() % (c.bound() + 1u);
            DAnswer           a     = answer(0u);
            DAnswer           b     = answer(0u);

            c.log.clear();
            cpp.log.clear();

            switch (random() % 20u)
            {
                case 0:
                case 1:
                case 2:
                case 3:
                    after = "bind";
                    c.bind(event, step);
                    cpp.bind(event, step);
                    break;
                case 4:
                    after = "unbind";
                    a = c.unbind(which);
                    b = cpp.unbind(which);
                    break;
                case 5:
                    after = "disable";
                    a = c.disable(which);
                    b = cpp.disable(which);
                    break;
                case 6:
                    after = "enable";
                    a = c.enable(which);
                    b = cpp.enable(which);
                    break;
                case 7:
                case 8:
                case 9:
                case 10:
                    after = "fire";
                    a = c.fire(event, value, value + 1);
                    b = cpp.fire(event, value, value + 1);
                    break;
                case 11:
                case 12:
                    after = "queue";
                    c.queue(event, value, value + 1);
                    cpp.queue(event, value, value + 1);
                    break;
                case 13:
                    after = "process";
                    a = c.process_queue(value % 4);
                    b = cpp.process_queue(value % 4);
                    break;
                case 14:
                    after = "process_all";
                    a = c.process_queue(-1);
                    b = cpp.process_queue(-1);
                    break;
                case 15:
                    after = "run";
                    trace.assign(random() % 4u, value);
                    a = c.run(event, trace);
                    b = cpp.run(event, trace);
                    break;
                case 16:
                    // a compiled word borrows its handlers' states in C
                    if (!_owns)
                    {
                        after = "compile";
                        c.compile(event);
                        cpp.compile(event);
                        compiled = true;
                    }
                    break;
                case 17:
                    if (compiled)
                    {
                        after = "a compiled word's run";
                        a = c.run_compiled(value, value + 1);
                        b = cpp.run_compiled(value, value + 1);
                    }
                    break;
                case 18:
                    // seldom, or the tables would never fill
                    if ((random() % 4u) == 0u)
                    {
                        after = "clear";
                        c.clear();
                        cpp.clear();
                    }
                    else
                    {
                        after = "clear_for";
                        c.clear_for(event);
                        cpp.clear_for(event);
                    }
                    break;
                default:
                    after = "clearing the queue";
                    c.clear_queue();
                    cpp.clear_queue();
                    break;
            }

            if (!(a == b))
            {
                std::printf("  seed %u, step %u: %s gave %lu %lu %lu in C and "
                            "%lu %lu %lu in C++\n",
                            _seed, step, after,
                            static_cast<unsigned long>(a.first),
                            static_cast<unsigned long>(a.second),
                            static_cast<unsigned long>(a.third),
                            static_cast<unsigned long>(b.first),
                            static_cast<unsigned long>(b.second),
                            static_cast<unsigned long>(b.third));

                return false;
            }

            if (!same(c, cpp, after, _seed, step))
            {
                return false;
            }

            // each state let go when its handler is, and not before
            if ( (_owns) && (c.live != cpp.live) )
            {
                std::printf("  seed %u, step %u, after %s: %ld states alive in "
                            "C and %ld in C++\n",
                            _seed, step, after, c.live, cpp.live);

                return false;
            }
        }

        return true;
    }
}

/*
tests_event_parity_scripts
  Random scripts whose handlers only answer: what a table, a registry, a queue
and a compiled word do.
  Tests the following:
  - the calls, their order and their payloads
  - every call's result, and what each side holds after it
*/
static
bool
tests_event_parity_scripts()
{
    for (unsigned seed = 1u; seed <= 400u; ++seed)
    {
        D_TEST_REQUIRE(script(seed, 200u, 0u, false));
    }

    return true;
}

/*
tests_event_parity_states
  The same, with states the C side owns.
  Tests the following:
  - a handler's state is let go at the same step on both sides
*/
static
bool
tests_event_parity_states()
{
    for (unsigned seed = 1001u; seed <= 1200u; ++seed)
    {
        D_TEST_REQUIRE(script(seed, 200u, 0u, true));
    }

    return true;
}

/*
tests_event_parity_reentry
  Random scripts whose handlers bind, unbind, enable, disable, fire and queue
while they are called.
  Tests the following:
  - what a change made by a handler does to the dispatch that called it
  - what it does to a dispatch inside it, and to the queue being processed
*/
static
bool
tests_event_parity_reentry()
{
    for (unsigned seed = 2001u; seed <= 2600u; ++seed)
    {
        D_TEST_REQUIRE(script(seed, 150u, 3u, false));
        D_TEST_REQUIRE(script(seed + 5000u, 150u, 3u, true));
    }

    return true;
}

/*
tests_event_parity_released
  States that edit the table as they are let go, no handler being called.
  Tests the following:
  - unbinding one, clearing an event and clearing the table, where the states
    let go unbind and disable others, or clear an event or the table themselves
  - unbinding one, where its state binds, unbinds, enables or disables one
  - every state is let go, the last of them with the dispatcher
*/
static
bool
tests_event_parity_released()
{
    for (unsigned seed = 1u; seed <= 600u; ++seed)
    {
        const int going  = ((seed % 2u) == 0u) ? GO_TAKING : GO_CHANGING;
        long      c_left = -1;
        long      cpp_left = -1;

        {
            std::mt19937 random(seed);
            DCSide       c(seed, 0u, true);
            DCppSide     cpp(seed, 0u);

            c.left    = &c_left;
            cpp.left  = &cpp_left;
            c.going   = going;
            cpp.going = going;

            for (unsigned step = 0u; step < 60u; ++step)
            {
                const unsigned    what  = random() % 16u;
                const int         event = static_cast<int>(random() %
                                                           EVENT_COUNT);
                const std::size_t which = random() % (c.bound() + 1u);
                const char*       after = "bind";

                if (what < 9u)
                {
                    const unsigned next = static_cast<unsigned>(c.bound());

                    c.bind(event, next);
                    cpp.bind(event, next);
                }
                else if (what < 11u)
                {
                    after = "enable";
                    D_TEST_REQUIRE(c.enable(which) == cpp.enable(which));
                }
                else if ( (what < 14u) || (going == GO_CHANGING) )
                {
                    after = "unbind";
                    D_TEST_REQUIRE(c.unbind(which) == cpp.unbind(which));
                }
                else if (what == 14u)
                {
                    after = "clear_for";
                    c.clear_for(event);
                    cpp.clear_for(event);
                }
                else
                {
                    after = "clear";
                    c.clear();
                    cpp.clear();
                }

                D_TEST_REQUIRE(same(c, cpp, after, seed, step));
                D_TEST_REQUIRE(c.live == cpp.live);
                D_TEST_REQUIRE(c.live == static_cast<long>(c.counts().first));

                // what is left is called alike
                D_TEST_REQUIRE(c.fire(event, 1, 2) == cpp.fire(event, 1, 2));
                D_TEST_REQUIRE(c.log == cpp.log);
            }

            // one bound by a state while C disposes of its table is not let go
            if (going == GO_CHANGING)
            {
                c.going   = GO_QUIETLY;
                cpp.going = GO_QUIETLY;
            }
        }

        D_TEST_REQUIRE(c_left == 0);
        D_TEST_REQUIRE(cpp_left == 0);
    }

    return true;
}

// c_probe
//   struct: a handler of C's that asks one thing on its first call.
struct c_probe
{
    struct dj_event_dispatcher* events;
    int                         ask;
    std::size_t                 calls;
    std::size_t                 told;
};

extern "C"
int32_t
parity_c_probe(
    void* _payload,
    void* _state
)
{
    c_probe* const probe = static_cast<c_probe*>(_state);

    (void)_payload;

    if (probe->calls++ == 0u)
    {
        if (probe->ask == 0)
        {
            d_event_queue_clear(&probe->events->queue);
        }
        else if (probe->ask == 1)
        {
            probe->told = d_event_dispatcher_pending(probe->events);
        }
        else
        {
            int more = 4;

            d_event_dispatcher_queue(probe->events,
                                     d_event_key_of_name("parity.number"),
                                     d_event_payload_make(&more,
                                                          sizeof(more),
                                                          1u));
            probe->told = d_event_dispatcher_process_all(probe->events,
                                                         D_NULLPTR);
        }
    }

    return static_cast<int32_t>(D_VERDICT_PASS);
}

/*
tests_event_parity_apart
  The three things the two sides do not do alike while a queue is processed, by
a handler that asks for one of them on the first of three occurrences.
  Tests the following:
  - clearing the queue: C drops the two still to come, C++ calls for them
  - how many are pending: C counts the three, C++ none
  - processing again, with a fourth queued: C refuses and leaves it, C++ calls
    for it at once
*/
static
bool
tests_event_parity_apart()
{
    // for each question: what processing gives, how often the handler is
    // called, what it was told, and what is left in the queue
    static const std::size_t C_DOES[3][4] =
    {
        { 1u, 1u, 0u, 0u },
        { 3u, 3u, 3u, 0u },
        { 3u, 3u, 0u, 1u }
    };
    static const std::size_t CPP_DOES[3][4] =
    {
        { 3u, 3u, 0u, 0u },
        { 3u, 3u, 0u, 0u },
        { 3u, 4u, 1u, 0u }
    };

    for (int ask = 0; ask < 3; ++ask)
    {
        struct dj_event_dispatcher c;
        c_probe                    probe = { &c, ask, 0u, 0u };
        DEventDispatcher           cpp;
        std::size_t                calls = 0u;
        std::size_t                told  = 0u;

        D_TEST_REQUIRE(d_event_dispatcher_init(&c, 0u, 0u, 0u, 0u) ==
                       D_EVENT_OK);
        d_event_dispatcher_bind(&c,
                                d_event_key_of_name("parity.number"),
                                d_event_step_make(&parity_c_probe, &probe),
                                D_NULLPTR,
                                D_NULLPTR);
        cpp.bind<DOnNumber>(
            [&cpp, &calls, &told, ask](int)
            {
                if (calls++ == 0u)
                {
                    if (ask == 0)
                    {
                        cpp.events().clear();
                    }
                    else if (ask == 1)
                    {
                        told = cpp.pending_events();
                    }
                    else
                    {
                        cpp.queue<DOnNumber>(4);
                        told = cpp.process_all();
                    }
                }
            });

        for (int i = 1; i <= 3; ++i)
        {
            d_event_dispatcher_queue(&c,
                                     d_event_key_of_name("parity.number"),
                                     d_event_payload_make(&i, sizeof(i), 1u));
            cpp.queue<DOnNumber>(i);
        }

        D_TEST_REQUIRE(d_event_dispatcher_process_all(&c, D_NULLPTR) ==
                       C_DOES[ask][0]);
        D_TEST_REQUIRE(probe.calls == C_DOES[ask][1]);
        D_TEST_REQUIRE(probe.told == C_DOES[ask][2]);
        D_TEST_REQUIRE(d_event_dispatcher_pending(&c) == C_DOES[ask][3]);
        d_event_dispatcher_dispose(&c);

        D_TEST_REQUIRE(cpp.process_all() == CPP_DOES[ask][0]);
        D_TEST_REQUIRE(calls == CPP_DOES[ask][1]);
        D_TEST_REQUIRE(told == CPP_DOES[ask][2]);
        D_TEST_REQUIRE(cpp.pending_events() == CPP_DOES[ask][3]);
    }

    return true;
}

/*
tests_event_parity_keys
  The events with a handler, counted.
  Tests the following:
  - binding and clearing count alike
  - unbinding an event's last handler: C counts the event no more, C++ until
    it is cleared
*/
static
bool
tests_event_parity_keys()
{
    DCSide   c(1u, 0u, false);
    DCppSide cpp(1u, 0u);

    for (int event = 0; event < EVENT_COUNT; ++event)
    {
        c.bind(event, 0u);
        cpp.bind(event, 0u);
        D_TEST_REQUIRE(c.key_count() == cpp.key_count());
    }

    c.unbind(1u);
    cpp.unbind(1u);
    D_TEST_REQUIRE(c.key_count() == 3u);
    D_TEST_REQUIRE(cpp.key_count() == 4u);

    c.clear_for(1);
    cpp.clear_for(1);
    D_TEST_REQUIRE(c.key_count() == cpp.key_count());

    c.clear();
    cpp.clear();
    D_TEST_REQUIRE( (c.key_count() == 0u) && (cpp.key_count() == 0u) );

    return true;
}

/*
tests_event_parity_constants
  C's inline functions as C++ has them, evaluated as it compiles where it can.
  Tests the following:
  - a verdict that consumes, and one that passes
  - a payload and an occurrence hold what they were made of
  - the unit step is a skip and passes; another gives its function's verdict
  - an event with no handler: nothing called, and pass
  - no registry, no word and no queue: no table, no letter, none pending
*/
static
bool
tests_event_parity_constants()
{
    D_PARITY_CONSTANT struct dj_event_payload payload =
        d_event_payload_make(D_NULLPTR,
                             8u,
                             2u);
    D_PARITY_CONSTANT struct dj_event_occurrence occurrence =
        d_event_occurrence_make(7u,
                                payload);
    D_PARITY_CONSTANT struct dj_event_step skip = d_event_step_skip();
    D_PARITY_CONSTANT struct dj_event_step taking =
        d_event_step_make(&always_consume,
                          D_NULLPTR);
    D_PARITY_CONSTANT struct dj_dispatch_result none =
        d_dispatch_result_empty();

    D_PARITY_CHECK(d_verdict_consumed(D_VERDICT_CONSUME));
    D_PARITY_CHECK(!d_verdict_consumed(D_VERDICT_PASS));

    D_PARITY_CHECK(payload.data == D_NULLPTR);
    D_PARITY_CHECK(payload.size == 8u);
    D_PARITY_CHECK(payload.arity == 2u);
    D_PARITY_CHECK(payload.flags == 0u);
    D_PARITY_CHECK(occurrence.key == 7u);
    D_PARITY_CHECK(occurrence.payload.size == 8u);

    D_PARITY_CHECK(d_event_step_is_skip(&PARITY_SKIP));
    D_PARITY_CHECK(!d_event_step_is_skip(&PARITY_TAKING));
    D_PARITY_CHECK(d_event_step_invoke(&PARITY_SKIP,
                                       D_NULLPTR) == D_VERDICT_PASS);
    D_PARITY_CHECK(d_event_step_invoke(&PARITY_TAKING,
                                       D_NULLPTR) == D_VERDICT_CONSUME);
    D_PARITY_CHECK(skip.fn == PARITY_SKIP.fn);
    D_PARITY_CHECK(taking.fn == PARITY_TAKING.fn);

    D_PARITY_CHECK(none.invoked == 0u);
    D_PARITY_CHECK(none.outcome == D_VERDICT_PASS);
    D_PARITY_CHECK(!d_dispatch_result_consumed(D_NULLPTR));

    D_PARITY_CHECK(d_event_registry_table(D_NULLPTR) == D_NULLPTR);
    D_PARITY_CHECK(d_event_registry_table_const(D_NULLPTR) == D_NULLPTR);
    D_PARITY_CHECK(d_event_word_size(D_NULLPTR) == 0u);
    D_PARITY_CHECK(d_event_queue_pending(D_NULLPTR) == 0u);
    D_PARITY_CHECK(d_event_queue_is_empty(D_NULLPTR));

    return true;
}

/*
tests_event_parity_merge
  One dispatcher merged into another.
  Tests the following:
  - how many handlers were taken in, their order and their masks
  - the one merged in is left as it was
  - one merged into itself has each of its words twice
*/
static
bool
tests_event_parity_merge()
{
    for (unsigned seed = 1u; seed <= 200u; ++seed)
    {
        std::mt19937 random(seed);
        // the ones merged in go last: the others hold their handlers
        DCSide       c_from(seed, 0u, false);
        DCSide       c_into(seed, 0u, false);
        DCppSide     cpp_from(seed, 0u);
        DCppSide     cpp_into(seed, 0u);
        const std::size_t total = random() % 12u;

        for (std::size_t i = 0; i < total; ++i)
        {
            const int      event = static_cast<int>(random() % EVENT_COUNT);
            const unsigned what  = random() % 4u;
            DSide&         c     = (what < 2u) ? c_into : c_from;
            DSide&         cpp   = (what < 2u) ? static_cast<DSide&>(cpp_into)
                                               : static_cast<DSide&>(cpp_from);

            c.bind(event, static_cast<unsigned>(i));
            cpp.bind(event, static_cast<unsigned>(i));

            if ((what % 2u) == 1u)
            {
                c.disable(c.bound() - 1u);
                cpp.disable(cpp.bound() - 1u);
            }
        }

        D_TEST_REQUIRE(c_into.merge(c_from) == cpp_into.merge(cpp_from));
        D_TEST_REQUIRE(same(c_into, cpp_into, "merge", seed, 0u));
        D_TEST_REQUIRE(same(c_from, cpp_from, "being merged", seed, 0u));

        for (int event = 0; event < EVENT_COUNT; ++event)
        {
            // a handler taken in reports to the side it was bound on
            const DAnswer a = c_into.fire(event, 5, 6);
            const DAnswer b = cpp_into.fire(event, 5, 6);

            D_TEST_REQUIRE(a == b);
            D_TEST_REQUIRE(c_into.log == cpp_into.log);
            D_TEST_REQUIRE(c_from.log == cpp_from.log);
        }

        const std::size_t before = c_into.counts().first;

        D_TEST_REQUIRE(c_into.merge(c_into) == before);
        D_TEST_REQUIRE(cpp_into.merge(cpp_into) == before);
        D_TEST_REQUIRE(c_into.counts().first == before * 2u);
        D_TEST_REQUIRE(same(c_into, cpp_into, "merging itself", seed, 1u));

        for (int event = 0; event < EVENT_COUNT; ++event)
        {
            D_TEST_REQUIRE(c_into.fire(event, 7, 8) ==
                           cpp_into.fire(event, 7, 8));
            D_TEST_REQUIRE(c_into.log == cpp_into.log);
            D_TEST_REQUIRE(c_from.log == cpp_from.log);
        }
    }

    return true;
}

NS_END  // testing
NS_END  // djinterp

int
main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_event_parity_scripts,
                    "scripts whose handlers only answer"),
        D_TEST_CASE(tests_event_parity_states,
                    "a handler's state, let go when it is unbound"),
        D_TEST_CASE(tests_event_parity_reentry,
                    "scripts whose handlers change what is calling them"),
        D_TEST_CASE(tests_event_parity_released,
                    "states that edit the table as they are let go"),
        D_TEST_CASE(tests_event_parity_apart,
                    "what the two do not do alike while a queue is processed"),
        D_TEST_CASE(tests_event_parity_keys,
                    "the events with a handler, counted"),
        D_TEST_CASE(tests_event_parity_constants,
                    "C's inline functions, as constants where they can be"),
        D_TEST_CASE(tests_event_parity_merge,
                    "one dispatcher merged into another")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "dispatcher",
          "a dj_event_dispatcher and a DEventDispatcher, step by step",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "event",
        "C's event core against C++'s",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "event parity",
                              modules,
                              1);
}
