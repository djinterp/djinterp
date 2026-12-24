/*******************************************************************************
* djinterp [paradigm]                                                pattern.hpp
*
* A type-agnostic pattern primitive with four faces.
*   A pattern is a four-faced view of a structural specification:
*
*     1. predicate face  - operator()(input)             -> bool
*     2. extractor face  - extract(input)                -> DMatchResult
*     3. renderer  face  - render(captures)              -> input
*     4. rewrite   face  - rewrite(input, key, value)    -> input
*
*   The four faces are derived from the same compiled spec. Because the
* predicate face has the shape of a callable returning bool, a conforming
* pattern composes directly with the predicate combinators in
* functional/predicate.hpp (predicate_and, predicate_or, predicate_not) and with
* any callable-consuming primitive in functional/compose.hpp or
* functional/fn_builder.hpp.
*   This header defines the CRTP base from which all concrete patterns derive,
* along with the capture map, the match result, and the three generic
* combinators (pattern_and, pattern_or, pattern_not). A conforming derived
* pattern must provide:
*     - `input_type`      typedef
*     - `key_type`        typedef
*     - `value_type`      typedef
*     - `bool          do_match(const input_type&) const;`
*     - `DMatchResult  do_extract(const input_type&) const;`
*     - `input_type    do_render(const capture_map_type&) const;`
*     - `input_type    do_rewrite(const input_type&,
*                                 const key_type&,
*                                 const value_type&) const;`
* The base enforces its contract through SFINAE traits and deferred
* static_asserts - no virtual dispatch, no tag types.
*
* HOW TO USE
* ----------
*   Include it, derive a pattern from the CRTP base and give it the four do_
* hooks; then call it as a predicate, extract its captures, render captures
* back to an input, or rewrite one capture; pattern_and, pattern_or and
* pattern_not combine patterns.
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
* path:      /inc/djinterp/cpp/paradigm/pattern/pattern.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  STATUS CODES
    ------------
2.  CAPTURE MAP
    -----------
    1.  capacity
    2.  lookup
    3.  mutation
    4.  iteration
    5.  storage access
3.  MATCH RESULT
    ------------
4.  PATTERN (CRTP BASE)
    -------------------
    1.  predicate face (operator())
    2.  match face
    3.  extractor face
    4.  renderer face
    5.  rewrite face
5.  PATTERN TRAITS
    --------------
6.  COMBINATORS
    -----------
    1.  pattern_and
    2.  pattern_or
    3.  pattern_not
7.  C++20 CONCEPTS
    --------------
*/

#ifndef DJINTERP_PARADIGM_PATTERN_HPP
#define DJINTERP_PARADIGM_PATTERN_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::is_same, std::decay
#include <utility>      // std::move, std::forward
#include <vector>       // std::vector
// djinterp
#include "../../djinterp.hpp"           // framework root
#include "../../meta/type_utility.hpp"  // void_t
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int32_t


NS_DJINTERP

// forward declarations
template<typename Type, typename = void> struct pattern_has_input_type;
template<typename Type, typename = void> struct pattern_has_key_type;
template<typename Type, typename = void> struct pattern_has_value_type;
template<typename Type, typename = void> struct pattern_has_do_match;
template<typename Type, typename = void> struct pattern_has_do_extract;
template<typename Type, typename = void> struct pattern_has_do_render;
template<typename Type, typename = void> struct pattern_has_do_rewrite;


//==============================================================================
// 1.  STATUS CODES
//==============================================================================

// DPatternStatus
//   typedef: classifies the outcome of a pattern operation.
typedef re_std::int32_t DPatternStatus;

// DPatternStatus*
//   constants: standard pattern status codes.  Derived patterns
// may define additional codes above DPatternStatusUserBase.
constexpr DPatternStatus DPatternStatusOk          =  0;
constexpr DPatternStatus DPatternStatusNoMatch     =  1;
constexpr DPatternStatus DPatternStatusAmbiguous   =  2;
constexpr DPatternStatus DPatternStatusKeyNotFound =  3;
constexpr DPatternStatus DPatternStatusMalformed   =  4;
constexpr DPatternStatus DPatternStatusUserBase    = 64;


//==============================================================================
// 2.  CAPTURE MAP
//==============================================================================

// DPatternCapture
//   struct: a single key -> value binding produced by extraction.
template<typename Key,
         typename Value>
struct DPatternCapture
{
    Key     key;
    Value   value;

    // DPatternCapture (default)
    /**
     * @brief Constructs a capture of a value-initialized key and value.
     */
    DPatternCapture()
        : key  (),
          value()
    {}

    // DPatternCapture (copy)
    /**
     * @brief Constructs a capture binding a key to a value, copied.
     *
     * @param[in] _key    the key.
     * @param[in] _value  the value.
     */
    DPatternCapture(
        const Key&   _key,
        const Value& _value
    )
        : key  (_key),
          value(_value)
    {}

    // DPatternCapture (move)
    /**
     * @brief Constructs a capture binding a key to a value, moved.
     *
     * @param[in] _key    the key, moved from.
     * @param[in] _value  the value, moved from.
     */
    DPatternCapture(
        Key&&   _key,
        Value&& _value
    )
        : key  (std::move(_key)),
          value(std::move(_value))
    {}
};

// DPatternCaptureMap
//   class: ordered list of DPatternCapture entries with by-key
// lookup.  Preserves insertion order (matching DTextTemplate's
// binding semantics) and supports replace-on-set.
template<typename Key,
         typename Value>
class DPatternCaptureMap
{
public:
    using capture_type   = DPatternCapture<Key, Value>;
    using storage_type   = std::vector<capture_type>;
    using iterator       = typename storage_type::iterator;
    using const_iterator = typename storage_type::const_iterator;
    using size_type      = std::size_t;
    using key_type       = Key;
    using value_type     = Value;

    // DPatternCaptureMap
    /**
     * @brief Constructs an empty map.
     */
    DPatternCaptureMap()
        : m_entries()
    {}

    // 2.1    capacity
    //--------------------------------------------------------------------------
    // empty
    /**
     * @brief Whether the map binds no key.
     *
     * @return `true` if it binds none.
     */
    D_NODISCARD
    bool empty() const
    {
        return m_entries.empty();
    }

    // size
    /**
     * @brief The number of bindings.
     *
     * @return their number.
     */
    D_NODISCARD
    size_type size() const
    {
        return m_entries.size();
    }

    // clear
    /**
     * @brief Removes every binding.
     */
    void clear()
    {
        m_entries.clear();

        return;
    }

    // 2.2    lookup
    //--------------------------------------------------------------------------
    // find
    /**
     * @brief A pointer to the value bound to _key, or nullptr if the key is
     *        absent.
     *
     * @param[in] _key  the key.
     * @return a pointer to the value bound to _key, or nullptr if the key is
     *         absent.
     */
    D_NODISCARD
    const Value* find(
        const Key& _key
    ) const
    {
        for (const auto& e : m_entries)
        {
            if (e.key == _key)
            {
                return &e.value;
            }
        }

        return nullptr;
    }

    // find (mutable)
    /**
     * @brief Mutable overload of find().
     *
     * @param[in] _key  the key.
     * @return a pointer to the value bound to `_key`, or `nullptr` if the key
     *         is absent.
     */
    D_NODISCARD
    Value* find(
        const Key& _key
    )
    {
        for (auto& e : m_entries)
        {
            if (e.key == _key)
            {
                return &e.value;
            }
        }

        return nullptr;
    }

    // has
    /**
     * @brief Whether _key is bound.
     *
     * @param[in] _key  the key.
     * @return `true` if _key is bound.
     */
    D_NODISCARD
    bool has(
        const Key& _key
    ) const
    {
        return (find(_key) != nullptr);
    }

    // 2.3    mutation
    //--------------------------------------------------------------------------
    // set
    /**
     * @brief Binds _key to _value, replacing any existing binding.
     *
     * @param[in] _key    the key.
     * @param[in] _value  the value.
     * @return `*this`, for chaining.
     */
    DPatternCaptureMap& set(
        const Key&   _key,
        const Value& _value
    )
    {
        Value* existing = find(_key);

        if (existing)
        {
            *existing = _value;
        }
        else
        {
            m_entries.emplace_back(_key,
                                   _value);
        }

        return *this;
    }

    // set (move)
    /**
     * @brief Binds _key to _value, replacing any existing binding; moves them
     *        in.
     *
     * @param[in] _key    the key, moved from.
     * @param[in] _value  the value, moved from.
     * @return `*this`, for chaining.
     */
    DPatternCaptureMap& set(
        Key&&   _key,
        Value&& _value
    )
    {
        Value* existing = find(_key);

        if (existing)
        {
            *existing = std::move(_value);
        }
        else
        {
            m_entries.emplace_back(std::move(_key),
                                   std::move(_value));
        }

        return *this;
    }

    // erase
    /**
     * @brief Removes the binding for _key, returning true if a binding was
     *        removed.
     *
     * @param[in] _key  the key.
     * @return `true` if a binding was removed.
     */
    bool erase(
        const Key& _key
    )
    {
        for (auto it = m_entries.begin();
             it != m_entries.end();
             ++it)
        {
            if (it->key == _key)
            {
                m_entries.erase(it);

                return true;
            }
        }

        return false;
    }

    // merge
    /**
     * @brief Copies bindings from _other into this map.
     *
     * @param[in] _other      the map to copy bindings from.
     * @param[in] _overwrite  whether a key already bound here takes `_other`'s
     *                        value.
     *
     * Keys already present in this map are overwritten when _overwrite is true;
     * otherwise they are preserved.
     */
    void merge(
        const DPatternCaptureMap& _other,
        bool                      _overwrite = true
    )
    {
        for (const auto& e : _other.m_entries)
        {
            if ( (_overwrite) ||
                 (!has(e.key)) )
            {
                set(e.key,
                    e.value);
            }
        }

        return;
    }

    // 2.4    iteration
    //--------------------------------------------------------------------------
    // begin
    /**
     * @brief An iterator at the first binding.
     *
     * @return the iterator.
     */
    iterator begin()
    {
        return m_entries.begin();
    }

    // end
    /**
     * @brief An iterator past the last binding.
     *
     * @return the iterator.
     */
    iterator end()
    {
        return m_entries.end();
    }

    // begin (const)
    /**
     * @brief An iterator at the first binding.
     *
     * @return the iterator.
     */
    const_iterator begin() const
    {
        return m_entries.begin();
    }

    // end (const)
    /**
     * @brief An iterator past the last binding.
     *
     * @return the iterator.
     */
    const_iterator end() const
    {
        return m_entries.end();
    }

    // 2.5    storage access
    //--------------------------------------------------------------------------
    // entries
    /**
     * @brief The bindings, in insertion order.
     *
     * @return a const reference to them.
     */
    D_NODISCARD
    const storage_type& entries() const
    {
        return m_entries;
    }

private:
    storage_type m_entries;
};


//==============================================================================
// 3.  MATCH RESULT
//==============================================================================

// DPatternMatchResult
//   struct: result of applying a pattern's extractor face.
// Carries the matched flag, a status code, and the populated
// capture map.  Default-constructed = no match.
template<typename Key,
         typename Value>
struct DPatternMatchResult
{
    using capture_map_type = DPatternCaptureMap<Key, Value>;

    bool                m_matched;
    DPatternStatus      m_status;
    capture_map_type    m_captures;

    // DPatternMatchResult (default)
    /**
     * @brief Constructs an unmatched result.
     */
    DPatternMatchResult()
        : m_matched (false),
          m_status  (DPatternStatusNoMatch),
          m_captures()
    {}

    // DPatternMatchResult (success)
    /**
     * @brief Constructs a match carrying its captures.
     *
     * @param[in] _captures  the captures the input bound.
     */
    explicit DPatternMatchResult(
        capture_map_type _captures
    )
        : m_matched (true),
          m_status  (DPatternStatusOk),
          m_captures(std::move(_captures))
    {}

    // DPatternMatchResult (failure)
    /**
     * @brief Constructs a failed match.
     *
     * @param[in] _status  why the match failed.
     */
    explicit DPatternMatchResult(
        DPatternStatus _status
    )
        : m_matched (false),
          m_status  (_status),
          m_captures()
    {}

    // operator bool
    /**
     * @brief Whether the input matched.
     *
     * @return `matched`.
     */
    D_NODISCARD
    explicit operator bool() const
    {
        return m_matched;
    }
};


//==============================================================================
// 4.  PATTERN (CRTP BASE)
//==============================================================================

// (The traits DPattern<>'s static_asserts read are forward-declared at the
// top of the header, in djinterp, where section V defines them. A second set
// of forward declarations in djinterp::traits stayed behind when the traits
// moved; nothing defined those, so naming one was an incomplete type. It
// went 2026-11-09.)

// DPattern
//   class: generic CRTP base for all concrete pattern types.
// Provides the four public faces (operator(), match, extract,
// render, rewrite) by forwarding to the derived implementation,
// and exposes a uniform composition surface.
//
//   Conformance of the derived type is checked via deferred
// static_asserts in the public methods, mirroring the
// approach used in parse/scanner.hpp.
template<typename Derived>
class DPattern
{
public:
    using derived_type = Derived;

    // 4.1    predicate face (operator())
    //--------------------------------------------------------------------------
    // operator()
    /**
     * @brief Predicate face: whether the input conforms to the pattern.
     *
     * @param[in] _in  the input.
     * @return `true` iff it does.
     *
     * Allows a conforming pattern to act as a predicate in any
     * predicate-consuming combinator.
     */
    template<typename D = derived_type>
    D_NODISCARD bool
    operator()(
        const typename D::input_type& _in
    ) const
    {
        m_check_conformance();

        return m_self().do_match(_in);
    }

    // 4.2    match face
    //--------------------------------------------------------------------------
    // match
    /**
     * @brief Whether the input conforms to the pattern; operator()'s explicit
     *        alias.
     *
     * @param[in] _in  the input.
     * @return `true` iff it does.
     */
    template<typename D = derived_type>
    D_NODISCARD bool
    match(
        const typename D::input_type& _in
    ) const
    {
        m_check_conformance();

        return m_self().do_match(_in);
    }

    // 4.3    extractor face
    //--------------------------------------------------------------------------
    // extract
    /**
     * @brief A match result populated with the captures bound by the input.
     *
     * @param[in] _in  the input.
     * @return a match result populated with the captures bound by the input.
     *
     * An unmatched input yields a result with matched == false.
     */
    template<typename D = derived_type>
    D_NODISCARD DPatternMatchResult<typename D::key_type,
                                     typename D::value_type>
    extract(
        const typename D::input_type& _in
    ) const
    {
        m_check_conformance();

        return m_self().do_extract(_in);
    }

    // 4.4    renderer face
    //--------------------------------------------------------------------------
    // render
    /**
     * @brief Produces an input value from a capture map, substituting bound
     *        values at each capture point.
     *
     * @param[in] _captures  the captures.
     * @return the input value.
     */
    template<typename D = derived_type>
    D_NODISCARD typename D::input_type
    render(
        const DPatternCaptureMap<typename D::key_type,
                                  typename D::value_type>& _captures
    ) const
    {
        m_check_conformance();

        return m_self().do_render(_captures);
    }

    // 4.5    rewrite face
    //--------------------------------------------------------------------------
    // rewrite
    /**
     * @brief Parses _in, replaces the capture for _key with _value, and
     *        re-renders.
     *
     * @param[in] _in     the input.
     * @param[in] _key    the key.
     * @param[in] _value  the value.
     * @return the re-rendered input, or `_in` unchanged where it does not
     *         match.
     *
     * Captures other than _key are preserved. If _in does not match the
     * pattern, the input is returned unchanged.
     */
    template<typename D = derived_type>
    D_NODISCARD typename D::input_type
    rewrite(
        const typename D::input_type& _in,
        const typename D::key_type&   _key,
        const typename D::value_type& _value
    ) const
    {
        m_check_conformance();

        return m_self().do_rewrite(_in,
                                   _key,
                                   _value);
    }

protected:
    DPattern() = default;
    ~DPattern() = default;

private:
    // self
    /**
     * @brief The derived pattern: the CRTP cast.
     *
     * @return a reference to it.
     */
    D_NODISCARD
    derived_type& m_self()
    {
        return *static_cast<derived_type*>(this);
    }

    // self (const)
    /**
     * @brief The derived pattern: the CRTP cast.
     *
     * @return a const reference to it.
     */
    D_NODISCARD
    const derived_type& m_self() const
    {
        return *static_cast<const derived_type*>(this);
    }

    // check_conformance
    /**
     * @brief Deferred static_assert checks that fire only on first use of the
     *        public faces.
     *
     * Mirrors the approach used by parse/scanner<>.
     */
    static
    void m_check_conformance()
    {
        static_assert(
            pattern_has_input_type<derived_type>::value,
            "Pattern must define a public `input_type` typedef.");

        static_assert(
            pattern_has_key_type<derived_type>::value,
            "Pattern must define a public `key_type` typedef.");

        static_assert(
            pattern_has_value_type<derived_type>::value,
            "Pattern must define a public `value_type` typedef.");

        static_assert(
            pattern_has_do_match<derived_type>::value,
            "Pattern must define a public `do_match` member "
            "function returning a bool-convertible value.");

        static_assert(
            pattern_has_do_extract<derived_type>::value,
            "Pattern must define a public `do_extract` member "
            "function returning a pattern_match_result.");

        static_assert(
            pattern_has_do_render<derived_type>::value,
            "Pattern must define a public `do_render` member "
            "function returning an input_type.");

        static_assert(
            pattern_has_do_rewrite<derived_type>::value,
            "Pattern must define a public `do_rewrite` member "
            "function returning an input_type.");
    }
};


//==============================================================================
// 5.  PATTERN TRAITS
//==============================================================================

    // pattern_has_input_type
    //   trait: detects a public `input_type` typedef.
    template<typename Type, typename>
    struct pattern_has_input_type : std::false_type
    {};

    template<typename Type>
    struct pattern_has_input_type<Type,
        void_t<typename Type::input_type>> : std::true_type
    {};

    // pattern_has_key_type
    //   trait: detects a public `key_type` typedef.
    template<typename Type, typename>
    struct pattern_has_key_type : std::false_type
    {};

    template<typename Type>
    struct pattern_has_key_type<Type,
        void_t<typename Type::key_type>> : std::true_type
    {};

    // pattern_has_value_type
    //   trait: detects a public `value_type` typedef.
    template<typename Type, typename>
    struct pattern_has_value_type : std::false_type
    {};

    template<typename Type>
    struct pattern_has_value_type<Type,
        void_t<typename Type::value_type>> : std::true_type
    {};

    // pattern_has_do_match
    //   trait: detects a callable `do_match(input_type) -> bool`.
    template<typename Type, typename>
    struct pattern_has_do_match : std::false_type
    {};

    template<typename Type>
    struct pattern_has_do_match<Type, void_t<
        decltype(
            static_cast<bool>(
                std::declval<const Type&>().do_match(
                    std::declval<
                        const typename Type::input_type&>()))
        )>> : std::true_type
    {};

    // pattern_has_do_extract
    //   trait: detects a callable `do_extract(input_type)`.
    template<typename Type, typename>
    struct pattern_has_do_extract : std::false_type
    {};

    template<typename Type>
    struct pattern_has_do_extract<Type, void_t<
        decltype(
            std::declval<const Type&>().do_extract(
                std::declval<
                    const typename Type::input_type&>())
        )>> : std::true_type
    {};

    // pattern_has_do_render
    //   trait: detects a callable
    // `do_render(capture_map_type) -> input_type`.
    template<typename Type, typename>
    struct pattern_has_do_render : std::false_type
    {};

    template<typename Type>
    struct pattern_has_do_render<Type, void_t<
        decltype(
            std::declval<const Type&>().do_render(
                std::declval<
                    const DPatternCaptureMap<
                        typename Type::key_type,
                        typename Type::value_type>&>())
        )>> : std::true_type
    {};

    // pattern_has_do_rewrite
    //   trait: detects a callable
    // `do_rewrite(input_type, key_type, value_type) -> input_type`.
    template<typename Type, typename>
    struct pattern_has_do_rewrite : std::false_type
    {};

    template<typename Type>
    struct pattern_has_do_rewrite<Type, void_t<
        decltype(
            std::declval<const Type&>().do_rewrite(
                std::declval<const typename Type::input_type&>(),
                std::declval<const typename Type::key_type&>(),
                std::declval<const typename Type::value_type&>())
        )>> : std::true_type
    {};

    // is_pattern
    //   trait: composite trait - true iff Type satisfies the
    // full pattern protocol.
    template<typename Type>
    struct is_pattern
    {
        static constexpr bool value =
            ( pattern_has_input_type <Type>::value  &&
              pattern_has_key_type   <Type>::value  &&
              pattern_has_value_type <Type>::value  &&
              pattern_has_do_match   <Type>::value  &&
              pattern_has_do_extract <Type>::value  &&
              pattern_has_do_render  <Type>::value  &&
              pattern_has_do_rewrite <Type>::value );
    };

    // is_pattern_v
    //   value: convenience alias for is_pattern<Type>::value; a variable
    // template, so C++14 and up.
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    template<typename Type>
    constexpr bool is_pattern_v = is_pattern<Type>::value;
#endif


//==============================================================================
// 6.  COMBINATORS
//==============================================================================

// 6.1    pattern_and
//------------------------------------------------------------------------------
// DPatternAndCombinator
//   class: combinator that matches iff both child patterns match.
// Extraction merges both capture maps (right-hand keys win on
// collision).  Render delegates to the right-hand pattern.
// Rewrite delegates to the right-hand pattern.
template<typename PatternA,
         typename PatternB>
class DPatternAndCombinator
    : public DPattern<DPatternAndCombinator<PatternA, PatternB>>
{
public:
    using input_type       = typename PatternA::input_type;
    using key_type         = typename PatternA::key_type;
    using value_type       = typename PatternA::value_type;
    using capture_map_type = DPatternCaptureMap<key_type, value_type>;
    using match_result_type =
        DPatternMatchResult<key_type, value_type>;

    static_assert(
        std::is_same<typename PatternA::input_type,
                     typename PatternB::input_type>::value,
        "pattern_and requires matching input_type on both sides.");

    static_assert(
        std::is_same<typename PatternA::key_type,
                     typename PatternB::key_type>::value,
        "pattern_and requires matching key_type on both sides.");

    static_assert(
        std::is_same<typename PatternA::value_type,
                     typename PatternB::value_type>::value,
        "pattern_and requires matching value_type on both sides.");

    // DPatternAndCombinator
    /**
     * @brief Constructs the conjunction of two patterns.
     *
     * @param[in] _a  the first pattern.
     * @param[in] _b  the second pattern.
     */
    template<typename AFwd,
             typename BFwd>
    DPatternAndCombinator(
        AFwd&& _a,
        BFwd&& _b
    )
        : m_a(std::forward<AFwd>(_a)),
          m_b(std::forward<BFwd>(_b))
    {}

    // do_match
    /**
     * @brief Whether the input matches both patterns.
     *
     * @param[in] _in  the input.
     * @return `true` if it does.
     */
    D_NODISCARD
    bool do_match(
        const input_type& _in
    ) const
    {
        return ( (m_a.do_match(_in)) &&
                 (m_b.do_match(_in)) );
    }

    // do_extract
    /**
     * @brief Extracts both patterns' captures, the second's winning a key both
     *        bind.
     *
     * @param[in] _in  the input.
     * @return the match with the merged captures; unmatched where either side
     *         fails.
     */
    D_NODISCARD
    match_result_type do_extract(
        const input_type& _in
    ) const
    {
        auto a = m_a.do_extract(_in);

        if (!a.m_matched)
        {
            return match_result_type(DPatternStatusNoMatch);
        }

        auto b = m_b.do_extract(_in);

        if (!b.m_matched)
        {
            return match_result_type(DPatternStatusNoMatch);
        }

        // merge: right-hand keys overwrite left on collision
        a.m_captures.merge(b.m_captures,
                           true);

        return match_result_type(std::move(a.m_captures));
    }

    // do_render
    /**
     * @brief Renders the captures through the second pattern.
     *
     * @param[in] _c  the captures.
     * @return the input value.
     */
    D_NODISCARD
    input_type do_render(
        const capture_map_type& _c
    ) const
    {
        return m_b.do_render(_c);
    }

    // do_rewrite
    /**
     * @brief Rewrites one capture through the second pattern.
     *
     * @param[in] _in  the input.
     * @param[in] _k   the key of the capture to replace.
     * @param[in] _v   its new value.
     * @return the re-rendered input.
     */
    D_NODISCARD
    input_type do_rewrite(
        const input_type& _in,
        const key_type&   _k,
        const value_type& _v
    ) const
    {
        return m_b.do_rewrite(_in,
                              _k,
                              _v);
    }

    // first
    /**
     * @brief The first pattern.
     *
     * @return a const reference to it.
     */
    D_NODISCARD
    const PatternA& first() const
    {
        return m_a;
    }

    // second
    /**
     * @brief The second pattern.
     *
     * @return a const reference to it.
     */
    D_NODISCARD
    const PatternB& second() const
    {
        return m_b;
    }

private:
    PatternA m_a;
    PatternB m_b;
};

// pattern_and
/**
 * @brief Constructs a DPatternAndCombinator from two patterns of matching type.
 *
 * @param[in] _a  the first pattern.
 * @param[in] _b  the second pattern.
 * @return the combinator.
 */
template<typename PatternA,
         typename PatternB>
D_NODISCARD
DPatternAndCombinator<typename std::decay<PatternA>::type,
                       typename std::decay<PatternB>::type>
pattern_and
(
    PatternA&& _a,
    PatternB&& _b
)
{
    return DPatternAndCombinator<
        typename std::decay<PatternA>::type,
        typename std::decay<PatternB>::type>(
            std::forward<PatternA>(_a),
            std::forward<PatternB>(_b));
}

// 6.2    pattern_or
//------------------------------------------------------------------------------
// DPatternOrCombinator
//   class: combinator that matches iff either child pattern
// matches.  Extraction returns the left-hand result if it
// matches, otherwise the right-hand result.  Render and rewrite
// delegate to the left-hand pattern.
template<typename PatternA,
         typename PatternB>
class DPatternOrCombinator
    : public DPattern<DPatternOrCombinator<PatternA, PatternB>>
{
public:
    using input_type       = typename PatternA::input_type;
    using key_type         = typename PatternA::key_type;
    using value_type       = typename PatternA::value_type;
    using capture_map_type = DPatternCaptureMap<key_type, value_type>;
    using match_result_type =
        DPatternMatchResult<key_type, value_type>;

    static_assert(
        std::is_same<typename PatternA::input_type,
                     typename PatternB::input_type>::value,
        "pattern_or requires matching input_type on both sides.");

    static_assert(
        std::is_same<typename PatternA::key_type,
                     typename PatternB::key_type>::value,
        "pattern_or requires matching key_type on both sides.");

    static_assert(
        std::is_same<typename PatternA::value_type,
                     typename PatternB::value_type>::value,
        "pattern_or requires matching value_type on both sides.");

    // DPatternOrCombinator
    /**
     * @brief Constructs the disjunction of two patterns.
     *
     * @param[in] _a  the first pattern.
     * @param[in] _b  the second pattern.
     */
    template<typename AFwd,
             typename BFwd>
    DPatternOrCombinator(
        AFwd&& _a,
        BFwd&& _b
    )
        : m_a(std::forward<AFwd>(_a)),
          m_b(std::forward<BFwd>(_b))
    {}

    // do_match
    /**
     * @brief Whether the input matches either pattern.
     *
     * @param[in] _in  the input.
     * @return `true` if it does.
     */
    D_NODISCARD
    bool do_match(
        const input_type& _in
    ) const
    {
        return ( (m_a.do_match(_in)) ||
                 (m_b.do_match(_in)) );
    }

    // do_extract
    /**
     * @brief Extracts the first pattern's captures, or the second's where the
     *        first fails.
     *
     * @param[in] _in  the input.
     * @return the match; unmatched where both fail.
     */
    D_NODISCARD
    match_result_type do_extract(
        const input_type& _in
    ) const
    {
        auto a = m_a.do_extract(_in);

        if (a.m_matched)
        {
            return a;
        }

        return m_b.do_extract(_in);
    }

    // do_render
    /**
     * @brief Renders the captures through the first pattern.
     *
     * @param[in] _c  the captures.
     * @return the input value.
     */
    D_NODISCARD
    input_type do_render(
        const capture_map_type& _c
    ) const
    {
        return m_a.do_render(_c);
    }

    // do_rewrite
    /**
     * @brief Rewrites one capture through the first pattern where it matches,
     *        and the second otherwise.
     *
     * @param[in] _in  the input.
     * @param[in] _k   the key of the capture to replace.
     * @param[in] _v   its new value.
     * @return the re-rendered input.
     */
    D_NODISCARD
    input_type do_rewrite(
        const input_type& _in,
        const key_type&   _k,
        const value_type& _v
    ) const
    {
        // delegate to whichever side actually matches
        if (m_a.do_match(_in))
        {
            return m_a.do_rewrite(_in,
                                  _k,
                                  _v);
        }

        return m_b.do_rewrite(_in,
                              _k,
                              _v);
    }

    // first
    /**
     * @brief The first pattern.
     *
     * @return a const reference to it.
     */
    D_NODISCARD
    const PatternA& first() const
    {
        return m_a;
    }

    // second
    /**
     * @brief The second pattern.
     *
     * @return a const reference to it.
     */
    D_NODISCARD
    const PatternB& second() const
    {
        return m_b;
    }

private:
    PatternA m_a;
    PatternB m_b;
};

// pattern_or
/**
 * @brief Constructs a DPatternOrCombinator.
 *
 * @param[in] _a  the first pattern.
 * @param[in] _b  the second pattern.
 * @return the combinator.
 */
template<typename PatternA,
         typename PatternB>
D_NODISCARD
DPatternOrCombinator<typename std::decay<PatternA>::type,
                      typename std::decay<PatternB>::type>
pattern_or
(
    PatternA&& _a,
    PatternB&& _b
)
{
    return DPatternOrCombinator<
        typename std::decay<PatternA>::type,
        typename std::decay<PatternB>::type>(
            std::forward<PatternA>(_a),
            std::forward<PatternB>(_b));
}

// 6.3    pattern_not
//------------------------------------------------------------------------------
// DPatternNotCombinator
//   class: combinator that matches iff the wrapped pattern does
// NOT match.  Extraction yields an empty capture map on success
// (i.e. when the input does not match the wrapped pattern).
// Render returns a default-constructed input_type.  Rewrite
// returns the input unchanged.
template<typename Pattern>
class DPatternNotCombinator
    : public DPattern<DPatternNotCombinator<Pattern>>
{
public:
    using input_type       = typename Pattern::input_type;
    using key_type         = typename Pattern::key_type;
    using value_type       = typename Pattern::value_type;
    using capture_map_type = DPatternCaptureMap<key_type, value_type>;
    using match_result_type =
        DPatternMatchResult<key_type, value_type>;

    // DPatternNotCombinator
    /**
     * @brief Constructs the negation of a pattern.
     *
     * @param[in] _p  the pattern.
     */
    template<typename PFwd>
    explicit DPatternNotCombinator(
        PFwd&& _p
    )
        : m_p(std::forward<PFwd>(_p))
    {}

    // do_match
    /**
     * @brief Whether the input fails the pattern.
     *
     * @param[in] _in  the input.
     * @return `true` if it does.
     */
    D_NODISCARD
    bool do_match(
        const input_type& _in
    ) const
    {
        return ( !m_p.do_match(_in) );
    }

    // do_extract
    /**
     * @brief Matches, with no capture, where the pattern fails.
     *
     * @param[in] _in  the input.
     * @return the match; unmatched where the pattern matches.
     */
    D_NODISCARD
    match_result_type do_extract(
        const input_type& _in
    ) const
    {
        if (m_p.do_match(_in))
        {
            return match_result_type(DPatternStatusNoMatch);
        }

        return match_result_type(capture_map_type());
    }

    // do_render
    /**
     * @brief Renders nothing: a negation has no capture point.
     *
     * @return a value-initialized input.
     */
    D_NODISCARD input_type
    do_render(
        const capture_map_type& /*_c*/
    ) const
    {
        return input_type();
    }

    // do_rewrite
    /**
     * @brief Leaves the input as it is: a negation has no capture to replace.
     *
     * @param[in] _in  the input.
     * @return `_in`.
     */
    D_NODISCARD input_type
    do_rewrite(
        const input_type& _in,
        const key_type&   /*_k*/,
        const value_type& /*_v*/
    ) const
    {
        return _in;
    }

    // inner
    /**
     * @brief The negated pattern.
     *
     * @return a const reference to it.
     */
    D_NODISCARD
    const Pattern& inner() const
    {
        return m_p;
    }

private:
    Pattern m_p;
};

// pattern_not
/**
 * @brief Constructs a DPatternNotCombinator.
 *
 * @param[in] _p  the pattern.
 * @return the combinator.
 */
template<typename Pattern>
D_NODISCARD
DPatternNotCombinator<typename std::decay<Pattern>::type>
pattern_not(
    Pattern&& _p
)
{
    return DPatternNotCombinator<
        typename std::decay<Pattern>::type>(
            std::forward<Pattern>(_p));
}


//==============================================================================
// 7.  C++20 CONCEPTS
//==============================================================================

#if ( defined(D_ENV_CPP_FEATURE_LANG_CONCEPTS) &&                             \
      (D_ENV_CPP_FEATURE_LANG_CONCEPTS == 1) )

// pattern_type
//   concept: constrains types that satisfy the full pattern
// protocol - input/key/value typedefs plus the four do_*
// member functions.
template<typename Type>
concept pattern_type = is_pattern<Type>::value;

#endif  // D_ENV_CPP_FEATURE_LANG_CONCEPTS

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARADIGM_PATTERN_HPP
