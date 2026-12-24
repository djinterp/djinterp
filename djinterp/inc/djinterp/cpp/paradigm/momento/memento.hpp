/*******************************************************************************
* djinterp [paradigm]                                                memento.hpp
*
* The memento pattern: snapshots, and undo and redo over them.
*   A comprehensive, container-agnostic, version-portable foundation for the
* memento pattern. It supports multiple snapshot strategies, undo/redo history
* management, and compile-time capability detection - all without coupling to
* any specific data structure.
*   Design. The module is organized in three layers:
*     1. traits - SFINAE-based detection of memento-related capabilities
*        (save/restore, clone, serialize, diff) on arbitrary types.
*     2. core - abstract and CRTP base classes that define the memento
*        protocol: originator (state owner), memento (snapshot), and
*        caretaker (history manager).
*     3. policies - pluggable snapshot strategies (deep copy, serialized,
*        delta/diff, external) and history policies (unlimited, bounded,
*        coalescing) that compose with the core via template parameters.
*   Portability:
*   - C++11  : core memento protocol, snapshot strategies, history stack,
*              SFINAE capability traits, caretaker, type-erased memento
*              (via re_std::any - RTTI-free, constexpr-capable)
*   - C++14  : generic lambda support in for_each_memento, make_caretaker
*   - C++17  : std::optional integration, string_view tags, if constexpr
*              dispatch, structured bindings
*   - C++20  : concept-constrained originator/memento/caretaker,
*              std::span for external buffer snapshots
*
* HOW TO USE
* ----------
*   Include it, give the type whose state is kept an originator face (save and
* restore), choose a snapshot strategy and a history policy, and let a
* caretaker hold the history: it saves, undoes and redoes.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/paradigm/momento/memento.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.09
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONFIGURATION & FEATURE GATES
    -----------------------------
    1.  D_MEMENTO_HAS_OPTIONAL
    2.  D_MEMENTO_HAS_CONCEPTS
    3.  D_MEMENTO_HAS_SPAN
    4.  D_MEMENTO_DEFAULT_HISTORY_CAPACITY
2.  CAPABILITY TRAITS
    -----------------
    1.  Individual method detection
    2.  Public trait accessors
3.  SNAPSHOT STRATEGIES (POLICIES)
    ------------------------------
    1.  DDeepCopySnapshot
    2.  DCloneSnapshot
    3.  DSerializedSnapshot
    4.  DDeltaSnapshot
    5.  DExternalSnapshot
4.  HISTORY POLICIES
    ----------------
    1.  DUnlimitedHistory
    2.  DBoundedHistory
    3.  DCoalescingHistory
5.  MEMENTO CORE
    ------------
    1.  DMementoMetadata
    2.  DMemento
    3.  DMementoOriginator (CRTP)
    4.  DMementoCaretaker
6.  UNDO / REDO STACK
    -----------------
    1.  DUndoRedoStack
7.  TYPE-ERASED MEMENTO (C++11+, via re_std::any)
    ---------------------------------------------
    1.  DAnyMemento
         1.  get (bool)
         2.  get (signed integral)
         3.  get (unsigned integral)
         4.  get (floating point)
         5.  get (enum)
         6.  get (pointer)
         7.  get (const, heap types)
         8.  get (mutable, heap types)
    2.  DAnyMementoCaretaker
8.  CONVENIENCE FACTORIES (C++14+)
    ------------------------------
    1.  make_memento
    2.  make_caretaker
9.  CONCEPT-CONSTRAINED INTERFACES (C++20+)
    ---------------------------------------
    1.  memento_source (concept)
    2.  memento_target (concept)
    3.  snapshot_strategy (concept)
    4.  history_policy (concept)
*/

#ifndef DJINTERP_PARADIGM_MOMENTO_MEMENTO_HPP
#define DJINTERP_PARADIGM_MOMENTO_MEMENTO_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::enable_if, std::decay
#include <vector>       // std::vector
// djinterp
#include "../../djinterp.hpp"           // framework root
#include "../../meta/type_utility.hpp"  // void_t
#include "../../meta/type_traits.hpp"   // D_VOID_T, through trait_detect.hpp
// re_std
#include "../../../../re_std/cpp/any/any.hpp"  // re_std::any, the
                                               // type-erased memento

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    // std
    #include <functional>  // std::reference_wrapper, std::cref
    #include <utility>     // std::move, std::forward
#endif

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    // std
    #include <optional>     // std::optional, std::nullopt
    #include <string_view>  // std::string_view
#endif

#if D_ENV_LANG_IS_CPP20_OR_HIGHER
    // std
    #include <concepts>  // std::convertible_to
    #include <span>      // std::span
#endif


//==============================================================================
// 1.  CONFIGURATION & FEATURE GATES
//==============================================================================

// 1.1    D_MEMENTO_HAS_OPTIONAL
//------------------------------------------------------------------------------
// D_MEMENTO_HAS_OPTIONAL
//   macro: 1 if std::optional is available (C++17+).
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    #define D_MEMENTO_HAS_OPTIONAL 1
#else
    #define D_MEMENTO_HAS_OPTIONAL 0
#endif

// 1.2    D_MEMENTO_HAS_CONCEPTS
//------------------------------------------------------------------------------
// D_MEMENTO_HAS_CONCEPTS
//   macro: 1 if concepts are available (C++20+).
#if D_ENV_LANG_IS_CPP20_OR_HIGHER
    #define D_MEMENTO_HAS_CONCEPTS 1
#else
    #define D_MEMENTO_HAS_CONCEPTS 0
#endif

// 1.3    D_MEMENTO_HAS_SPAN
//------------------------------------------------------------------------------
// D_MEMENTO_HAS_SPAN
//   macro: 1 if std::span is available (C++20+).
#if D_ENV_LANG_IS_CPP20_OR_HIGHER
    #define D_MEMENTO_HAS_SPAN 1
#else
    #define D_MEMENTO_HAS_SPAN 0
#endif

// 1.4    D_MEMENTO_DEFAULT_HISTORY_CAPACITY
//------------------------------------------------------------------------------
// D_MEMENTO_DEFAULT_HISTORY_CAPACITY
//   macro: default maximum number of snapshots retained by bounded
// history policies. Users may define this before including memento.hpp.
#ifndef D_MEMENTO_DEFAULT_HISTORY_CAPACITY
    #define D_MEMENTO_DEFAULT_HISTORY_CAPACITY 64
#endif

NS_DJINTERP


//==============================================================================
// 2.  CAPABILITY TRAITS
//==============================================================================

NS_INTERNAL

    // 2.1    Individual method detection
    //--------------------------------------------------------------------------

    // has_save_state_method
    //   trait: detects Type::save_state() returning a snapshot object.
    template<typename Type,
             typename = void>
    struct has_save_state_method : std::false_type
    {};

    template<typename Type>
    struct has_save_state_method<Type, void_t<
        decltype(std::declval<const Type>().save_state())
    >> : std::true_type
    {};

    // has_restore_state_method
    //   trait: detects Type::restore_state(snapshot) accepting the type
    // returned by save_state().
    template<typename Type,
             typename = void>
    struct has_restore_state_method : std::false_type
    {};

    template<typename Type>
    struct has_restore_state_method<Type, void_t<
        decltype(std::declval<Type>().restore_state(
            std::declval<const Type>().save_state()))
    >> : std::true_type
    {};

    // has_clone_method
    //   trait: detects Type::clone() returning a copy of the object.
    template<typename Type,
             typename = void>
    struct has_clone_method : std::false_type
    {};

    template<typename Type>
    struct has_clone_method<Type, void_t<
        decltype(std::declval<const Type>().clone())
    >> : std::true_type
    {};

    // has_serialize_method
    //   trait: detects Type::serialize() returning a byte-like sequence.
    template<typename Type,
             typename = void>
    struct has_serialize_method : std::false_type
    {};

    template<typename Type>
    struct has_serialize_method<Type, void_t<
        decltype(std::declval<const Type>().serialize())
    >> : std::true_type
    {};

    // has_deserialize_method
    //   trait: detects a static Type::deserialize(...) factory or a member
    // deserialize() accepting the output of serialize().
    template<typename Type,
             typename = void>
    struct has_deserialize_method : std::false_type
    {};

    template<typename Type>
    struct has_deserialize_method<Type, void_t<
        decltype(std::declval<Type>().deserialize(
            std::declval<const Type>().serialize()))
    >> : std::true_type
    {};

    // has_diff_method
    //   trait: detects Type::diff(other) producing a delta between two states.
    template<typename Type,
             typename = void>
    struct has_diff_method : std::false_type
    {};

    template<typename Type>
    struct has_diff_method<Type, void_t<
        decltype(std::declval<const Type>().diff(
            std::declval<const Type>()))
    >> : std::true_type
    {};

    // has_apply_diff_method
    //   trait: detects Type::apply_diff(delta) to reconstruct state from
    // a delta.
    template<typename Type,
             typename = void>
    struct has_apply_diff_method : std::false_type
    {};

    template<typename Type>
    struct has_apply_diff_method<Type, void_t<
        decltype(std::declval<Type>().apply_diff(
            std::declval<const Type>().diff(std::declval<const Type>())))
    >> : std::true_type
    {};

    // has_equality_operator
    //   trait: detects operator==(const Type&, const Type&).
    template<typename Type,
             typename = void>
    struct has_equality_operator : std::false_type
    {};

    template<typename Type>
    struct has_equality_operator<Type, void_t<
        decltype(std::declval<const Type>() == std::declval<const Type>())
    >> : std::true_type
    {};

NS_END  // internal

// 2.2    Public trait accessors
//------------------------------------------------------------------------------

// is_memento_capable
//   trait: true if Type has both save_state() and restore_state().
template<typename Type>
struct is_memento_capable
{
    static constexpr bool value =
        ( internal::has_save_state_method<Type>::value &&
          internal::has_restore_state_method<Type>::value );
};

// is_copyable_memento_capable
//   trait: true if Type is copy-constructible (enabling deep-copy snapshots).
template<typename Type>
struct is_copyable_memento_capable
{
    static constexpr bool value = std::is_copy_constructible<Type>::value;
};

// is_clonable_memento_capable
//   trait: true if Type provides clone().
template<typename Type>
struct is_clonable_memento_capable
{
    static constexpr bool value = internal::has_clone_method<Type>::value;
};

// is_serializable_memento_capable
//   trait: true if Type provides serialize() and deserialize().
template<typename Type>
struct is_serializable_memento_capable
{
    static constexpr bool value =
        ( internal::has_serialize_method<Type>::value &&
          internal::has_deserialize_method<Type>::value );
};

// is_diff_memento_capable
//   trait: true if Type provides diff() and apply_diff().
template<typename Type>
struct is_diff_memento_capable
{
    static constexpr bool value =
        ( internal::has_diff_method<Type>::value &&
          internal::has_apply_diff_method<Type>::value );
};

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

    template<typename Type>
    constexpr bool is_memento_capable_v =
        is_memento_capable<Type>::value;

    template<typename Type>
    constexpr bool is_copyable_memento_capable_v =
        is_copyable_memento_capable<Type>::value;

    template<typename Type>
    constexpr bool is_clonable_memento_capable_v =
        is_clonable_memento_capable<Type>::value;

    template<typename Type>
    constexpr bool is_serializable_memento_capable_v =
        is_serializable_memento_capable<Type>::value;

    template<typename Type>
    constexpr bool is_diff_memento_capable_v =
        is_diff_memento_capable<Type>::value;

#endif

// DMementoCapability
//   struct: aggregate classification of a type's memento support.
template<typename Type>
struct DMementoCapability
{
    static constexpr bool has_save_restore =
        is_memento_capable<Type>::value;

    static constexpr bool has_copy =
        is_copyable_memento_capable<Type>::value;

    static constexpr bool has_clone =
        is_clonable_memento_capable<Type>::value;

    static constexpr bool has_serialization =
        is_serializable_memento_capable<Type>::value;

    static constexpr bool has_diff =
        is_diff_memento_capable<Type>::value;

    static constexpr bool has_equality =
        internal::has_equality_operator<Type>::value;

    // true if any snapshot strategy is viable
    static constexpr bool is_snapshottable =
        ( has_save_restore  ||
          has_copy          ||
          has_clone         ||
          has_serialization );
};


//==============================================================================
// 3.  SNAPSHOT STRATEGIES (POLICIES)
//==============================================================================

// Each snapshot strategy is a stateless policy class with two static methods:
//   static auto capture(const State& s) -> snapshot_type;
//   static void restore(State& s, const snapshot_type& snap);
//
// The caretaker and DUndoRedoStack are parameterized on these policies.

// 3.1    DDeepCopySnapshot
//------------------------------------------------------------------------------
// DDeepCopySnapshot
//   policy: captures state by copy construction and restores by copy
// assignment. The simplest strategy; requires State to be copyable.
struct DDeepCopySnapshot
{
    // snapshot_type_for
    //   type: for a given state type, the snapshot is a plain copy.
    template<typename State>
    using snapshot_type_for = State;

    // capture
    /**
     * @brief Captures a state by copying it.
     *
     * @param[in] _state  the state.
     * @return the copy.
     */
    template<typename State>
    static
    State capture(
        const State& _state
    )
    {
        return _state;
    }

    // restore
    /**
     * @brief Restores a state by assigning the snapshot to it.
     *
     * @param[in,out] _state     the state to overwrite.
     * @param[in]     _snapshot  the snapshot to restore.
     */
    template<typename State>
    static
    void restore(
        State&       _state,
        const State& _snapshot
    )
    {
        _state = _snapshot;

        return;
    }
};

// 3.2    DCloneSnapshot
//------------------------------------------------------------------------------
// DCloneSnapshot
//   policy: captures state via State::clone() and restores by copy
// assignment. For types where copy construction is disabled but a
// virtual or explicit clone is provided.
struct DCloneSnapshot
{
    template<typename State>
    using snapshot_type_for = decltype(std::declval<const State>().clone());

    // capture
    /**
     * @brief Captures a state through its clone().
     *
     * @param[in] _state  the state.
     * @return the clone.
     */
    template<typename State>
    static
    auto capture(
        const State& _state
    ) -> decltype(_state.clone())
    {
        return _state.clone();
    }

    // restore
    /**
     * @brief Restores a state by assigning the clone to it.
     *
     * @param[in,out] _state     the state to overwrite.
     * @param[in]     _snapshot  the snapshot to restore.
     */
    template<typename State>
    static
    void restore(
        State& _state,
        const decltype(std::declval<const State>().clone())& _snapshot
    )
    {
        _state = _snapshot;

        return;
    }
};

// 3.3    DSerializedSnapshot
//------------------------------------------------------------------------------
// DSerializedSnapshot
//   policy: captures state via State::serialize() and restores via
// State::deserialize(). Snapshots are stored in the serialized form
// (typically std::vector<char> or std::string), enabling compact
// storage and potential persistence.
struct DSerializedSnapshot
{
    template<typename State>
    using snapshot_type_for = decltype(std::declval<const State>().serialize());

    // capture
    /**
     * @brief Captures a state through its serialize().
     *
     * @param[in] _state  the state.
     * @return the serialized state.
     */
    template<typename State>
    static
    auto capture(
        const State& _state
    ) -> decltype(_state.serialize())
    {
        return _state.serialize();
    }

    // restore
    /**
     * @brief Restores a state through its deserialize().
     *
     * @param[in,out] _state     the state to overwrite.
     * @param[in]     _snapshot  the snapshot to restore.
     */
    template<typename State>
    static
    void restore(
        State& _state,
        const decltype(std::declval<const State>().serialize())& _snapshot
    )
    {
        _state.deserialize(_snapshot);

        return;
    }
};

// 3.4    DDeltaSnapshot
//------------------------------------------------------------------------------
NS_INTERNAL

    // delta_record
    //   struct: stores a delta (diff) between two states and holds a
    // reference baseline for reconstruction.
    template<typename DiffType>
    struct delta_record
    {
        DiffType m_diff;
        bool     m_is_baseline;

        // delta_record (default)
        /**
         * @brief Constructs an empty, non-baseline record.
         */
        delta_record()
            : m_diff(),
              m_is_baseline(false)
        {}

        // delta_record (diff)
        /**
         * @brief Constructs a record of a diff.
         *
         * @param[in] _d         the diff.
         * @param[in] _baseline  whether the diff is against a
         *                       default-constructed state.
         */
        explicit delta_record(
            DiffType _d,
            bool     _baseline = false
        )
            : m_diff(std::move(_d)),
              m_is_baseline(_baseline)
        {}
    };

NS_END  // internal

// DDeltaSnapshot
//   policy: captures state as a diff from the previous state. The first
// capture is always a full baseline. Subsequent captures store only the
// delta (via State::diff()). Restoration walks deltas back to the
// nearest baseline.
//
// Note: this policy is stateful at the strategy level - the caretaker
// must store the previous state for computing diffs. The policy itself
// provides the diff/apply_diff wrappers.
struct DDeltaSnapshot
{
    template<typename State>
    using diff_type =
        decltype(std::declval<const State>().diff(std::declval<const State>()));

    template<typename State>
    using snapshot_type_for = internal::delta_record<diff_type<State>>;

    // capture_baseline
    /**
     * @brief Captures a full-state diff acting as a baseline.
     *
     * @param[in] _state  the state.
     * @return the baseline record.
     */
    template<typename State>
    static
    snapshot_type_for<State> capture_baseline(
        const State& _state
    )
    {
        // baseline: diff against a default-constructed state
        return snapshot_type_for<State>(
            _state.diff(State{}),
            true);
    }

    // capture_delta
    /**
     * @brief Captures the diff between _previous and _current.
     *
     * @param[in] _previous  the state before.
     * @param[in] _current   the state after.
     * @return the delta record.
     */
    template<typename State>
    static
    snapshot_type_for<State> capture_delta(
        const State& _previous,
        const State& _current
    )
    {
        return snapshot_type_for<State>(
            _current.diff(_previous),
            false);
    }

    // restore_from_baseline
    /**
     * @brief Restores state from a baseline delta.
     *
     * @param[in,out] _state   the state to overwrite.
     * @param[in]     _record  the delta.
     */
    template<typename State>
    static
    void restore_from_baseline(
        State&                          _state,
        const snapshot_type_for<State>& _record
    )
    {
        State base{};
        base.apply_diff(_record.m_diff);
        _state = std::move(base);

        return;
    }

    // apply_delta
    /**
     * @brief Applies a non-baseline delta to the current state.
     *
     * @param[in,out] _state   the state to update.
     * @param[in]     _record  the delta.
     */
    template<typename State>
    static
    void apply_delta(
        State&                          _state,
        const snapshot_type_for<State>& _record
    )
    {
        _state.apply_diff(_record.m_diff);

        return;
    }
};

// 3.5    DExternalSnapshot
//------------------------------------------------------------------------------
// DExternalSnapshot
//   policy: delegates capture and restore to user-supplied callables.
// Useful when the snapshot mechanism lives outside the state object
// (e.g., a database transaction, a file checkpoint, or a third-party
// serialization library).
template<typename CaptureCallable,
         typename RestoreCallable>
struct DExternalSnapshot
{
    CaptureCallable m_capture_fn;
    RestoreCallable m_restore_fn;

    template<typename State>
    using snapshot_type_for = decltype(std::declval<CaptureCallable>()(
                                  std::declval<const State&>()));

    // capture
    /**
     * @brief Captures a state through the capture function.
     *
     * @param[in] _state  the state.
     * @return the snapshot.
     */
    template<typename State>
    auto capture(
        const State& _state
    ) const -> snapshot_type_for<State>
    {
        return m_capture_fn(_state);
    }

    // restore
    /**
     * @brief Restores a state through the restore function.
     *
     * @param[in,out] _state     the state to overwrite.
     * @param[in]     _snapshot  the snapshot to restore.
     */
    template<typename State,
             typename Snapshot>
    void restore(
        State&          _state,
        const Snapshot& _snapshot
    ) const
    {
        m_restore_fn(_state,
                     _snapshot);

        return;
    }
};

#if D_ENV_LANG_IS_CPP14_OR_HIGHER

    // make_external_snapshot
    /**
     * @brief Factory for DExternalSnapshot policies.
     *
     * @param[in] _capture  makes a snapshot from a state.
     * @param[in] _restore  writes a snapshot back into a state.
     * @return the policy.
     */
    template<typename CaptureFn,
             typename RestoreFn>
    D_CONSTEXPR_INLINE
    auto
    make_external_snapshot(
        CaptureFn&& _capture,
        RestoreFn&& _restore
    ) -> DExternalSnapshot<typename std::decay<CaptureFn>::type,
                           typename std::decay<RestoreFn>::type>
    {
        return { std::forward<CaptureFn>(_capture),
                 std::forward<RestoreFn>(_restore) };
    }

#endif  // D_ENV_LANG_IS_CPP14_OR_HIGHER


//==============================================================================
// 4.  HISTORY POLICIES
//==============================================================================

// History policies control how the caretaker manages its stack of
// mementos. Each policy provides:
//   static bool should_push(const container& history, const snapshot& s);
//   static void after_push(container& history);

// 4.1    DUnlimitedHistory
//------------------------------------------------------------------------------
// DUnlimitedHistory
//   policy: retains all snapshots with no eviction.
struct DUnlimitedHistory
{
    // should_push
    /**
     * @brief Whether a snapshot goes into the history: always.
     *
     * @return `true`.
     */
    template<typename Container,
             typename Snapshot>
    static bool
    should_push(
        const Container& /* _history */,
        const Snapshot&  /* _snapshot */
    )
    {
        return true;
    }

    // after_push
    /**
     * @brief Trims the history after a push: never.
     */
    template<typename Container>
    static void
    after_push(
        Container& /* _history */
    )
    {
        return;
    }
};

// 4.2    DBoundedHistory
//------------------------------------------------------------------------------
// DBoundedHistory
//   policy: retains at most MaxSize snapshots, evicting the oldest
// when the limit is reached.
template<std::size_t MaxSize = D_MEMENTO_DEFAULT_HISTORY_CAPACITY>
struct DBoundedHistory
{
    static constexpr std::size_t max_size = MaxSize;

    // should_push
    /**
     * @brief Whether a snapshot goes into the history: always.
     *
     * @return `true`.
     */
    template<typename Container,
             typename Snapshot>
    static bool
    should_push(
        const Container& /* _history */,
        const Snapshot&  /* _snapshot */
    )
    {
        return true;
    }

    // after_push
    /**
     * @brief Trims the history to MaxSize, dropping the oldest.
     *
     * @param[in,out] _history  the history to trim.
     */
    template<typename Container>
    static void
    after_push(
        Container& _history
    )
    {
        while (_history.size() > MaxSize)
        {
            _history.erase(_history.begin());
        }

        return;
    }
};

// 4.3    DCoalescingHistory
//------------------------------------------------------------------------------
// DCoalescingHistory
//   policy: suppresses duplicate consecutive snapshots. A new snapshot
// is only pushed if it differs from the most recent one (requires
// operator== on the snapshot type).
struct DCoalescingHistory
{
    // should_push
    /**
     * @brief Whether a snapshot goes into the history: only when it differs
     *        from the most recent one.
     *
     * @param[in] _history   the history.
     * @param[in] _snapshot  the snapshot to push.
     * @return `true` for an empty history or a different snapshot.
     */
    template<typename Container,
             typename Snapshot>
    static
    bool should_push(
        const Container& _history,
        const Snapshot&  _snapshot
    )
    {
        if (_history.empty())
        {
            return true;
        }

        return !(_history.back().m_state == _snapshot);
    }

    // after_push
    /**
     * @brief Trims the history after a push: never.
     */
    template<typename Container>
    static void
    after_push(
        Container& /* _history */
    )
    {
        return;
    }
};


//==============================================================================
// 5.  MEMENTO CORE
//==============================================================================

// 5.1    DMementoMetadata
//------------------------------------------------------------------------------
// DMementoMetadata
//   struct: optional metadata attached to each snapshot. Stores a
// monotonic sequence number and a user-provided description tag.
struct DMementoMetadata
{
    std::size_t m_sequence;

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    std::string_view m_tag;
#endif

    // DMementoMetadata (default)
    /**
     * @brief Constructs metadata of sequence number 0 and no tag.
     */
    DMementoMetadata()
        : m_sequence(0)
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
        , m_tag()
#endif
    {}

    // DMementoMetadata (sequence)
    /**
     * @brief Constructs metadata of a sequence number.
     *
     * @param[in] _seq  the memento's sequence number.
     */
    explicit DMementoMetadata(
        std::size_t _seq
    )
        : m_sequence(_seq)
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
        , m_tag()
#endif
    {}

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    // DMementoMetadata (sequence + tag)
    /**
     * @brief Constructs metadata of a sequence number and a tag.
     *
     * @param[in] _seq  the memento's sequence number.
     * @param[in] _tag  a descriptive tag.
     */
    DMementoMetadata(
        std::size_t      _seq,
        std::string_view _tag
    )
        : m_sequence(_seq),
          m_tag(_tag)
    {}
#endif
};

// 5.2    DMemento
//------------------------------------------------------------------------------
// DMemento
//   struct: a single snapshot entry pairing captured state with metadata.
template<typename Snapshot>
struct DMemento
{
    using snapshot_type = Snapshot;

    Snapshot         m_state;
    DMementoMetadata m_meta;

    // DMemento (default)
    /**
     * @brief Constructs a memento of a value-initialized snapshot.
     */
    DMemento()
        : m_state(),
          m_meta()
    {}

    // DMemento (snapshot)
    /**
     * @brief Constructs a memento of a snapshot.
     *
     * @param[in] _s  the snapshot, moved in.
     * @param[in] _m  its metadata.
     */
    explicit DMemento(
        Snapshot         _s,
        DMementoMetadata _m = DMementoMetadata()
    )
        : m_state(std::move(_s)),
          m_meta(_m)
    {}
};

// 5.3    DMementoOriginator (CRTP)
//------------------------------------------------------------------------------
// DMementoOriginator
//   class: CRTP base that injects save/restore protocol into a state-
// owning class. Derived is the concrete type; SnapshotPolicy is the
// strategy used to capture and restore snapshots.
//
// Derived must be accessible via static_cast from this base; it
// represents the complete state object.
//
// Usage:
//   class editor_state
//       : public DMementoOriginator<editor_state, DDeepCopySnapshot>
//   {
//       std::string text;
//   public:
//       // DDeepCopySnapshot uses copy ctor/assignment - nothing
//       // extra needed.
//   };
//
//   editor_state state;
//   auto snap = state.create_memento();
//   // ... mutate state ...
//   state.restore_memento(snap);
template<typename Derived,
         typename SnapshotPolicy = DDeepCopySnapshot>
class DMementoOriginator
{
public:
    using snapshot_policy = SnapshotPolicy;
    using snapshot_type   = typename SnapshotPolicy::template
                                snapshot_type_for<Derived>;
    using memento_type    = DMemento<snapshot_type>;

    // create_memento
    /**
     * @brief Captures the current state as a memento.
     *
     * @return the memento.
     */
    memento_type
    create_memento() const
    {
        const Derived& self = static_cast<const Derived&>(*this);
        snapshot_type snap    = SnapshotPolicy::capture(self);

        memento_type m(std::move(snap),
                       DMementoMetadata(m_sequence++));

        return m;
    }

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    // create_memento (tagged)
    /**
     * @brief Captures the current state with a descriptive tag.
     *
     * @param[in] _tag  a descriptive tag.
     * @return the memento.
     */
    memento_type
    create_memento(
        std::string_view _tag
    ) const
    {
        const Derived& self = static_cast<const Derived&>(*this);
        snapshot_type snap    = SnapshotPolicy::capture(self);

        memento_type m(std::move(snap),
                       DMementoMetadata(m_sequence++,
                                        _tag));

        return m;
    }
#endif

    // restore_memento
    /**
     * @brief Restores state from a previously captured memento.
     *
     * @param[in] _memento  the memento.
     */
    void
    restore_memento(
        const memento_type& _memento
    )
    {
        Derived& self = static_cast<Derived&>(*this);

        // preserve the originator's own bookkeeping across the restore: a
        // whole-object snapshot policy (e.g. DDeepCopySnapshot) round-trips
        // m_sequence through the snapshotted state, which would otherwise
        // rewind the monotonic memento counter.
        const std::size_t saved_sequence = m_sequence;
        SnapshotPolicy::restore(self,
                                 _memento.m_state);
        m_sequence = saved_sequence;

        return;
    }

    // current_sequence
    /**
     * @brief The sequence number that will be assigned to the next memento.
     *
     * @return the sequence number that will be assigned to the next memento.
     */
    std::size_t
    current_sequence() const noexcept
    {
        return m_sequence;
    }

private:
    mutable std::size_t m_sequence = 0;
};

// 5.4    DMementoCaretaker
//------------------------------------------------------------------------------
// DMementoCaretaker
//   class: manages a history of mementos for a single originator.
// Parameterized on the snapshot type and the history eviction policy.
template<typename Snapshot,
         typename HistoryPolicy = DUnlimitedHistory>
class DMementoCaretaker
{
public:
    using snapshot_type  = Snapshot;
    using memento_type   = DMemento<Snapshot>;
    using history_policy = HistoryPolicy;
    using container_type = std::vector<memento_type>;
    using size_type      = std::size_t;

    // push
    /**
     * @brief Stores a memento into the history.
     *
     * @param[in] _m  the memento, moved in.
     *
     * The history policy may suppress or evict entries.
     */
    void
    push(
        memento_type _m
    )
    {
        if (HistoryPolicy::should_push(m_history,
                                       _m.m_state))
        {
            m_history.push_back(std::move(_m));
            HistoryPolicy::after_push(m_history);
        }

        return;
    }

    // pop
    /**
     * @brief Removes and returns the most recent memento.
     *
     * @return the memento.
     *
     * Undefined behaviour if history is empty; call empty() first.
     */
    memento_type
    pop()
    {
        memento_type m = std::move(m_history.back());
        m_history.pop_back();

        return m;
    }

#if D_MEMENTO_HAS_OPTIONAL

    // try_pop
    /**
     * @brief Removes and returns the most recent memento, or std::nullopt if
     *        the history is empty.
     *
     * @return the memento, or `std::nullopt` if the history is empty.
     */
    std::optional<memento_type>
    try_pop()
    {
        if (m_history.empty())
        {
            return std::nullopt;
        }

        return pop();
    }

#endif  // D_MEMENTO_HAS_OPTIONAL

    // peek
    /**
     * @brief The most recent memento; the history must not be empty.
     *
     * @return a const reference to it.
     */
    const memento_type&
    peek() const
    {
        return m_history.back();
    }

    // at
    /**
     * @brief Indexed access into the history (0 = oldest).
     *
     * @param[in] _index  the memento's index, 0 the oldest; must be below
     *                    size().
     * @return a const reference to it.
     */
    const memento_type&
    at(
        size_type _index
    ) const
    {
        return m_history[_index];
    }

    // size
    /**
     * @brief The number of mementos held.
     *
     * @return their number.
     */
    D_CONSTEXPR size_type
    size() const noexcept
    {
        return m_history.size();
    }

    // empty
    /**
     * @brief Whether no memento is held.
     *
     * @return `true` if none is.
     */
    D_CONSTEXPR bool
    empty() const noexcept
    {
        return m_history.empty();
    }

    // clear
    /**
     * @brief Removes every memento.
     */
    void
    clear()
    {
        m_history.clear();

        return;
    }

    // for_each
    /**
     * @brief Iterates over all mementos oldest-to-newest, invoking _fn(const
     *        memento_type&) for each.
     *
     * @param[in] _fn  called with each memento.
     */
    template<typename Fn>
    void
    for_each(
        Fn&& _fn
    ) const
    {
        for (const auto& m : m_history)
        {
            _fn(m);
        }

        return;
    }

    // for_each_reverse
    /**
     * @brief Iterates newest-to-oldest.
     *
     * @param[in] _fn  called with each memento.
     */
    template<typename Fn>
    void
    for_each_reverse(
        Fn&& _fn
    ) const
    {
        for (auto it = m_history.rbegin(); it != m_history.rend(); ++it)
        {
            _fn(*it);
        }

        return;
    }

private:
    container_type m_history;
};


//==============================================================================
// 6.  UNDO / REDO STACK
//==============================================================================

// 6.1    DUndoRedoStack
//------------------------------------------------------------------------------
// DUndoRedoStack
//   class: manages a dual-stack undo/redo history for an originator.
// Capturing a new checkpoint pushes to the undo stack and clears the
// redo stack (branching invalidates the forward history). Undo pops
// the undo stack and pushes to redo; redo does the reverse.
//
// Usage:
//   DUndoRedoStack<editor_state> history;
//   history.checkpoint(state);    // save current
//   // ... mutate state ...
//   history.undo(state);          // restore previous, push current to redo
//   history.redo(state);          // restore forward, push current to undo
template<typename State,
         typename SnapshotPolicy = DDeepCopySnapshot,
         typename HistoryPolicy   = DUnlimitedHistory>
class DUndoRedoStack
{
public:
    using snapshot_type = typename SnapshotPolicy::template
                              snapshot_type_for<State>;
    using memento_type  = DMemento<snapshot_type>;

    // checkpoint
    /**
     * @brief Captures the current state as an undo point.
     *
     * @param[in] _state  the state to capture.
     *
     * Clears the redo stack (forward history is invalidated by mutation).
     */
    void
    checkpoint(
        const State& _state
    )
    {
        memento_type m(
            SnapshotPolicy::capture(_state),
            DMementoMetadata(m_sequence++));

        m_undo.push(std::move(m));
        m_redo.clear();

        return;
    }

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    // checkpoint (tagged)
    /**
     * @brief Captures with a descriptive tag.
     *
     * @param[in] _state  the state to capture.
     * @param[in] _tag    a descriptive tag.
     */
    void
    checkpoint(
        const State&    _state,
        std::string_view _tag
    )
    {
        memento_type m(
            SnapshotPolicy::capture(_state),
            DMementoMetadata(m_sequence++,
                             _tag));

        m_undo.push(std::move(m));
        m_redo.clear();

        return;
    }
#endif

    // undo
    /**
     * @brief Restores the most recent undo snapshot into _state, pushing the
     *        current state onto the redo stack.
     *
     * @param[in,out] _state  the state, overwritten.
     * @return `true` if an undo was performed, `false` if the undo stack was
     *         empty.
     */
    bool
    undo(
        State& _state
    )
    {
        if (m_undo.empty())
        {
            return false;
        }

        // save current state to redo before restoring
        memento_type redo_point(
            SnapshotPolicy::capture(_state),
            DMementoMetadata(m_sequence++));
        m_redo.push(std::move(redo_point));

        // restore from undo
        memento_type prev = m_undo.pop();
        SnapshotPolicy::restore(_state,
                                 prev.m_state);

        return true;
    }

    // redo
    /**
     * @brief Restores the most recent redo snapshot into _state, pushing the
     *        current state onto the undo stack.
     *
     * @param[in,out] _state  the state, overwritten.
     * @return `true` if a redo was performed, `false` if the redo stack was
     *         empty.
     */
    bool
    redo(
        State& _state
    )
    {
        if (m_redo.empty())
        {
            return false;
        }

        // save current state to undo before restoring
        memento_type undo_point(
            SnapshotPolicy::capture(_state),
            DMementoMetadata(m_sequence++));
        m_undo.push(std::move(undo_point));

        // restore from redo
        memento_type next = m_redo.pop();
        SnapshotPolicy::restore(_state,
                                 next.m_state);

        return true;
    }

    // can_undo
    /**
     * @brief Whether an undo is available.
     *
     * @return `true` if one is.
     */
    bool
    can_undo() const noexcept
    {
        return !m_undo.empty();
    }

    // can_redo
    /**
     * @brief Whether a redo is available.
     *
     * @return `true` if one is.
     */
    bool
    can_redo() const noexcept
    {
        return !m_redo.empty();
    }

    // undo_depth
    /**
     * @brief The number of undo steps available.
     *
     * @return their number.
     */
    std::size_t
    undo_depth() const noexcept
    {
        return m_undo.size();
    }

    // redo_depth
    /**
     * @brief The number of redo steps available.
     *
     * @return their number.
     */
    std::size_t
    redo_depth() const noexcept
    {
        return m_redo.size();
    }

    // clear
    /**
     * @brief Removes every memento.
     */
    void
    clear()
    {
        m_undo.clear();
        m_redo.clear();
        m_sequence = 0;

        return;
    }

    // clear_redo
    /**
     * @brief Discards forward history only.
     */
    void
    clear_redo()
    {
        m_redo.clear();

        return;
    }

#if D_MEMENTO_HAS_OPTIONAL

    // peek_undo
    /**
     * @brief The snapshot at the top of the undo stack, or std::nullopt if
     *        empty.
     *
     * @return the snapshot at the top of the undo stack, or std::nullopt if
     *         empty.
     */
    std::optional<std::reference_wrapper<const memento_type>>
    peek_undo() const
    {
        if (m_undo.empty())
        {
            return std::nullopt;
        }

        return std::cref(m_undo.peek());
    }

    // peek_redo
    /**
     * @brief The snapshot at the top of the redo stack, or std::nullopt if
     *        empty.
     *
     * @return the snapshot at the top of the redo stack, or std::nullopt if
     *         empty.
     */
    std::optional<std::reference_wrapper<const memento_type>>
    peek_redo() const
    {
        if (m_redo.empty())
        {
            return std::nullopt;
        }

        return std::cref(m_redo.peek());
    }

#endif  // D_MEMENTO_HAS_OPTIONAL

private:
    DMementoCaretaker<snapshot_type, HistoryPolicy> m_undo;
    DMementoCaretaker<snapshot_type, HistoryPolicy> m_redo;
    std::size_t m_sequence = 0;
};


//==============================================================================
// 7.  TYPE-ERASED MEMENTO (C++11+, via re_std::any)
//==============================================================================

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// 7.1    DAnyMemento
//------------------------------------------------------------------------------
// DAnyMemento
//   class: type-erased memento that can store any snapshot type via
// re_std::any. Useful when a caretaker must manage heterogeneous
// state objects (e.g., a multi-document editor where each document
// type has a different snapshot representation).
//
// Uses re_std::any rather than std::any, making this available from
// C++11 with RTTI-free type identity (holds<T>() via function-pointer
// tags) and constexpr support for SBO-eligible types.
//
// The any_type / any_id_type aliases isolate the any namespace; if
// the any header moves to a different namespace, update these two
// aliases and everything flows.
class DAnyMemento
{
private:
    // ---- namespace isolation aliases ----
    // Change these if the any header lives in a different namespace.
    using any_type    = re_std::any;
    using any_id_type = re_std::any_type_id;

public:
    DAnyMemento() = default;

    // DAnyMemento (snapshot)
    /**
     * @brief Constructs a memento holding a snapshot of any type.
     *
     * @param[in] _snap  the snapshot, moved in.
     * @param[in] _meta  its metadata.
     */
    template<typename Snapshot>
    explicit DAnyMemento(
        Snapshot         _snap,
        DMementoMetadata _meta = DMementoMetadata()
    )
        : m_state(std::move(_snap)),
          m_meta(_meta)
    {}

    // has_value
    /**
     * @brief Whether a snapshot is stored.
     *
     * @return `true` if one is.
     */
    D_CONSTEXPR_CPP14
    bool has_value() const noexcept
    {
        return m_state.has_value();
    }

    // holds
    /**
     * @brief Whether the stored snapshot is of type Snapshot.
     *
     * @return `true` if it is.
     *
     * RTTI-free; uses any's function-pointer type identity.
     *
     * Note: no .template disambiguator - DAnyMemento is not a class template,
     * so m_state's type is not dependent.
     */
    template<typename Snapshot>
    D_CONSTEXPR
    bool holds() const noexcept
    {
        return m_state.holds<Snapshot>();
    }

    // 7.1.1
    // get (bool)
    /**
     * @brief The stored snapshot, as Snapshot; it must hold one (holds()).
     *
     * @return its value.
     */
    template<typename Snapshot,
             typename std::enable_if<
                 std::is_same<Snapshot, bool>::value,
                 int
             >::type = 0>
    D_CONSTEXPR Snapshot
    get() const noexcept
    {
        return m_state.get<Snapshot>();
    }

    // 7.1.2
    // get (signed integral)
    /**
     * @brief The stored snapshot, as Snapshot; it must hold one (holds()).
     *
     * @return its value.
     */
    template<typename Snapshot,
             typename std::enable_if<
                 ( std::is_integral<Snapshot>::value  &&
                   std::is_signed<Snapshot>::value    &&
                   !std::is_same<Snapshot, bool>::value ),
                 int
             >::type = 0>
    D_CONSTEXPR Snapshot
    get() const noexcept
    {
        return m_state.get<Snapshot>();
    }

    // 7.1.3
    // get (unsigned integral)
    /**
     * @brief The stored snapshot, as Snapshot; it must hold one (holds()).
     *
     * @return its value.
     */
    template<typename Snapshot,
             typename std::enable_if<
                 ( std::is_integral<Snapshot>::value  &&
                   std::is_unsigned<Snapshot>::value  &&
                   !std::is_same<Snapshot, bool>::value ),
                 int
             >::type = 0>
    D_CONSTEXPR Snapshot
    get() const noexcept
    {
        return m_state.get<Snapshot>();
    }

    // 7.1.4
    // get (floating point)
    /**
     * @brief The stored snapshot, as Snapshot; it must hold one (holds()).
     *
     * @return its value.
     */
    template<typename Snapshot,
             typename std::enable_if<
                 std::is_floating_point<Snapshot>::value,
                 int
             >::type = 0>
    D_CONSTEXPR Snapshot
    get() const noexcept
    {
        return m_state.get<Snapshot>();
    }

    // 7.1.5
    // get (enum)
    /**
     * @brief The stored snapshot, as Snapshot; it must hold one (holds()).
     *
     * @return its value.
     */
    template<typename Snapshot,
             typename std::enable_if<
                 std::is_enum<Snapshot>::value,
                 int
             >::type = 0>
    D_CONSTEXPR Snapshot
    get() const noexcept
    {
        return m_state.get<Snapshot>();
    }

    // 7.1.6
    // get (pointer)
    /**
     * @brief The stored snapshot, as Snapshot; it must hold one (holds()).
     *
     * @return its value.
     */
    template<typename Snapshot,
             typename std::enable_if<
                 std::is_pointer<Snapshot>::value,
                 int
             >::type = 0>
    D_CONSTEXPR Snapshot
    get() const noexcept
    {
        return m_state.get<Snapshot>();
    }

    // 7.1.7
    // get (const, heap types)
    /**
     * @brief The stored snapshot, as Snapshot; it must hold one (holds()).
     *
     * @return a const reference to it.
     */
    template<typename Snapshot,
             typename std::enable_if<
                 ( !std::is_integral<Snapshot>::value        &&
                   !std::is_floating_point<Snapshot>::value  &&
                   !std::is_enum<Snapshot>::value            &&
                   !std::is_pointer<Snapshot>::value ),
                 int
             >::type = 0>
    const Snapshot&
    get() const
    {
        return m_state.get<Snapshot>();
    }

    // 7.1.8
    // get (mutable, heap types)
    /**
     * @brief The stored snapshot, as Snapshot; it must hold one (holds()).
     *
     * @return a reference to it.
     */
    template<typename Snapshot,
             typename std::enable_if<
                 ( !std::is_integral<Snapshot>::value        &&
                   !std::is_floating_point<Snapshot>::value  &&
                   !std::is_enum<Snapshot>::value            &&
                   !std::is_pointer<Snapshot>::value ),
                 int
             >::type = 0>
    Snapshot&
    get()
    {
        return m_state.get<Snapshot>();
    }

    // metadata
    /**
     * @brief The associated metadata.
     *
     * @return the associated metadata.
     */
    const DMementoMetadata& metadata() const noexcept
    {
        return m_meta;
    }

    // type
    /**
     * @brief The any_type_id of the stored snapshot (a function pointer unique
     *        per type).
     *
     * @return the any_type_id of the stored snapshot (a function pointer unique
     *         per type).
     */
    D_CONSTEXPR_CPP14
    any_id_type type() const noexcept
    {
        return m_state.type();
    }

    // reset
    /**
     * @brief Clears the stored snapshot.
     */
    void reset()
    {
        m_state.reset();

        return;
    }

private:
    any_type         m_state;
    DMementoMetadata m_meta;
};

// 7.2    DAnyMementoCaretaker
//------------------------------------------------------------------------------
// DAnyMementoCaretaker
//   class: caretaker managing a history of type-erased mementos.
// Accepts DAnyMemento directly; the caller is responsible for
// type consistency at restore time. Available from C++11.
template<typename HistoryPolicy = DUnlimitedHistory>
class DAnyMementoCaretaker
{
public:
    using memento_type = DAnyMemento;
    using size_type    = std::size_t;

    // push
    /**
     * @brief Stores a memento into the history; the history policy may evict
     *        entries.
     *
     * @param[in] _m  the memento, moved in.
     */
    void
    push(
        DAnyMemento _m
    )
    {
        m_history.push_back(std::move(_m));
        HistoryPolicy::after_push(m_history);

        return;
    }

    // pop
    /**
     * @brief Removes and returns the most recent memento.
     *
     * @return the memento.
     *
     * Undefined behaviour if empty.
     */
    DAnyMemento
    pop()
    {
        DAnyMemento m = std::move(m_history.back());
        m_history.pop_back();

        return m;
    }

#if D_MEMENTO_HAS_OPTIONAL

    // try_pop
    /**
     * @brief Removes and returns the most recent memento, or std::nullopt if
     *        the history is empty.
     *
     * @return the memento, or `std::nullopt` if the history is empty.
     */
    std::optional<DAnyMemento>
    try_pop()
    {
        if (m_history.empty())
        {
            return std::nullopt;
        }

        return pop();
    }

#endif  // D_MEMENTO_HAS_OPTIONAL

    // peek
    /**
     * @brief The most recent memento; the history must not be empty.
     *
     * @return a const reference to it.
     */
    const DAnyMemento&
    peek() const
    {
        return m_history.back();
    }

    // size
    /**
     * @brief The number of mementos held.
     *
     * @return their number.
     */
    size_type
    size() const noexcept
    {
        return m_history.size();
    }

    // empty
    /**
     * @brief Whether no memento is held.
     *
     * @return `true` if none is.
     */
    bool
    empty() const noexcept
    {
        return m_history.empty();
    }

    // clear
    /**
     * @brief Removes every memento.
     */
    void
    clear()
    {
        m_history.clear();

        return;
    }

    // for_each
    /**
     * @brief Iterates oldest-to-newest.
     *
     * @param[in] _fn  called with each memento.
     */
    template<typename Fn>
    void
    for_each(
        Fn&& _fn
    ) const
    {
        for (const auto& m : m_history)
        {
            _fn(m);
        }

        return;
    }

private:
    std::vector<DAnyMemento> m_history;
};

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 8.  CONVENIENCE FACTORIES (C++14+)
//==============================================================================

#if D_ENV_LANG_IS_CPP14_OR_HIGHER

// 8.1    make_memento
//------------------------------------------------------------------------------
// make_memento
/**
 * @brief Captures the current state of an object using the given snapshot
 *        policy and wraps it in a memento.
 *
 * @param[in] _state  the state.
 * @return the memento.
 */
template<typename SnapshotPolicy = DDeepCopySnapshot,
         typename State>
inline auto
make_memento(
    const State& _state
)
    -> DMemento<typename SnapshotPolicy::template snapshot_type_for<State>>
{
    using snap_t = typename SnapshotPolicy::template snapshot_type_for<State>;

    return DMemento<snap_t>(
        SnapshotPolicy::capture(_state));
}

// restore_memento
/**
 * @brief Restores state from a memento using the given policy.
 *
 * @param[in,out] _state  the state, overwritten.
 * @param[in]     _m      the memento.
 */
template<typename SnapshotPolicy = DDeepCopySnapshot,
         typename State,
         typename Snapshot>
inline void
restore_memento(
    State&                   _state,
    const DMemento<Snapshot>& _m
)
{
    SnapshotPolicy::restore(_state,
                             _m.m_state);

    return;
}

// 8.2    make_caretaker
//------------------------------------------------------------------------------
// make_caretaker
/**
 * @brief Factory returning a caretaker with the specified snapshot and history
 *        policy types.
 *
 * @return the empty caretaker.
 */
template<typename Snapshot,
         typename HistoryPolicy = DUnlimitedHistory>
inline DMementoCaretaker<Snapshot, HistoryPolicy>
make_caretaker()
{
    return DMementoCaretaker<Snapshot, HistoryPolicy>{};
}

// make_undo_redo
/**
 * @brief Factory returning a DUndoRedoStack for a given state type and
 *        policies.
 *
 * @return the empty stack.
 */
template<typename State,
         typename SnapshotPolicy = DDeepCopySnapshot,
         typename HistoryPolicy   = DUnlimitedHistory>
inline DUndoRedoStack<State, SnapshotPolicy, HistoryPolicy>
make_undo_redo()
{
    return DUndoRedoStack<State, SnapshotPolicy, HistoryPolicy>{};
}

#endif  // D_ENV_LANG_IS_CPP14_OR_HIGHER


//==============================================================================
// 9.  CONCEPT-CONSTRAINED INTERFACES (C++20+)
//==============================================================================

#if D_MEMENTO_HAS_CONCEPTS

// 9.1    memento_source (concept)
//------------------------------------------------------------------------------
// memento_source
//   concept: constrains types that can produce snapshots. Requires
// either the save_state()/restore_state() protocol or copy
// constructibility.
template<typename Type>
concept memento_source =
    ( (requires(const Type& _t) { _t.save_state(); }  &&
       requires(Type& _t, const Type& _o)
       {
           _t.restore_state(_o.save_state());
       }) ||
      std::copy_constructible<Type> );

// 9.2    memento_target (concept)
//------------------------------------------------------------------------------
// memento_target
//   concept: constrains types that can accept restored state via
// copy assignment or a restore_state() method.
template<typename Type>
concept memento_target =
    ( std::is_copy_assignable<Type>::value ||
      requires(Type& _t, const Type& _o)
      {
          _t.restore_state(_o.save_state());
      } );

// 9.3    snapshot_strategy (concept)
//------------------------------------------------------------------------------
// snapshot_strategy
//   concept: constrains snapshot policy types. Must provide capture()
// and restore() static methods compatible with State.
template<typename Policy,
         typename State>
concept snapshot_strategy = requires(const State& _cs, State& _s)
{
    { Policy::capture(_cs) };
    { Policy::restore(_s, Policy::capture(_cs)) };
};

// 9.4    history_policy (concept)
//------------------------------------------------------------------------------
// history_policy
//   concept: constrains history eviction policies.
template<typename Policy,
         typename Container,
         typename Snapshot>
concept history_policy =
    requires(const Container& _ch,
             Container&       _h,
             const Snapshot&  _snap)
{
    { Policy::should_push(_ch, _snap) } -> std::convertible_to<bool>;
    { Policy::after_push(_h) };
};

// constrained_checkpoint
/**
 * @brief Concept-constrained checkpoint creation.
 *
 * @param[in] _state  the state.
 * @return the memento.
 */
template<typename       Policy = DDeepCopySnapshot,
         memento_source State>
requires snapshot_strategy<Policy, State>
inline auto
constrained_checkpoint(
    const State& _state
)
{
    return make_memento<Policy>(_state);
}

#endif  // D_MEMENTO_HAS_CONCEPTS

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARADIGM_MOMENTO_MEMENTO_HPP
