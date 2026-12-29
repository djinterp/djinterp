/*******************************************************************************
* djinterp [container]                                  sequential_container.hpp
*
* Sequential containers: a defined, stable element order.
*   A sequential container is any container for which element order is defined
* and stable. This includes:
*     - arrays (C arrays, std::array, std::vector, std::deque)
*     - lists (std::list, std::forward_list)
*     - strings (std::string, std::string_view)
*     - custom ordered containers (stacks, queues, ring buffers)
*   It does not include:
*     - unordered associative containers (std::unordered_map/set)
*     - cyclic graphs (no stable "first" element)
*     - multisets (iteration order is defined by comparator, not
*       insertion - use is_sorted_container instead)
*   The CRTP base provides order-dependent operations that work on any
* sequential container without knowing its storage layout:
*     - positional access (at, front, )
*     - slicing (sub-range extraction)
*     - rotation and reversal
*     - shift operations (logical shift left/right by N positions)
*     - order predicates (is_sorted, is_palindrome, etc.)
*   Derived classes implement the storage and expose begin()/end(). This base
* never allocates or owns data.
*
* HOW TO USE
* ----------
*   Include it and ask is_sequential_container<T> or sequential_kind<T>, or
* derive a container from DSequentialBase<Derived> for positional access,
* rotation, shifts and the order predicates.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/container/sequential_container.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.24
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SEQUENTIAL CONTAINER TRAITS
    ---------------------------
2.  DSequentialBase (CRTP)
    ----------------------
3.  FREE-FUNCTION ORDER ALGORITHMS
    ------------------------------
*/

#ifndef DJINTERP_CONTAINER_SEQUENTIAL_CONTAINER_HPP
#define DJINTERP_CONTAINER_SEQUENTIAL_CONTAINER_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <algorithm>    // std::fill, std::is_sorted, std::move
#include <cstddef>      // std::size_t, std::ptrdiff_t
#include <iterator>     // std::begin, std::end, std::advance
#include <type_traits>  // std::enable_if, std::false_type
#include <utility>      // std::declval, std::move
// djinterp
#include "../djinterp.hpp"                 // framework root
#include "./traits/container_traits.hpp"   // is_iterable_container,
                                           // has_data_accessor
#include "./iterator/iterator_traits.hpp"  // is_random_access_iterable,
                                           // is_bidirectional_iterable


NS_DJINTERP


//==============================================================================
// 1.  SEQUENTIAL CONTAINER TRAITS
//==============================================================================

// is_sequential_container
//   type trait: true if the container preserves insertion order. Structurally:
// iterable + NOT unordered associative (no hasher/key_equal) + NOT flagged as
// unordered. This is broader than is_sequence_container (which requires
// front/insert/erase per the STL named requirement). A forward_list is
// sequential but not always a full SequenceContainer.
NS_INTERNAL

    template<typename Container,
             typename = void>
    struct has_hasher_check : std::false_type
    {};

    template<typename Container>
    struct has_hasher_check<Container,
        std::void_t<typename Container::hasher>>
        : std::true_type
    {};

NS_END  // internal

template<typename Type>
struct is_sequential_container
{
    using clean_type = clean_t<Type>;

    static constexpr bool value =
        ( is_iterable_container_v<clean_type> &&
          !internal::has_hasher_check<
               clean_type>::value );
};

#if D_ENV_CPP_FEATURE_LANG_INLINE_VARIABLES
template<typename Type>
inline constexpr bool is_sequential_container_v =
    is_sequential_container<Type>::value;

#endif
// DSequentialKind
//   enum: classifies the sequential storage model.
enum class DSequentialKind
{
    // unknown or non-sequential
    none,

    // contiguous random-access (array, vector)
    array_like,

    // node-based bidirectional (list)
    list_like,

    // node-based forward-only (forward_list, slist)
    forward_list_like,

    // double-ended contiguous segments (deque)
    deque_like,

    // string / text buffer
    string_like
};

NS_INTERNAL

    template<typename Type,
             typename = void>
    struct has_c_str_check : std::false_type
    {};

    template<typename Type>
    struct has_c_str_check<Type,
        std::void_t<decltype(
            std::declval<const Type&>().c_str())>>
        : std::true_type
    {};

    template<typename Type>
    struct DSequentialKindHelper
    {
        using clean_type = clean_t<Type>;

        static constexpr DSequentialKind value =
            // string-like (has c_str())
            has_c_str_check<clean_type>::value
                ? DSequentialKind::string_like

            // contiguous + random-access
            : ( has_data_accessor_v<clean_type> &&
                is_random_access_iterable_v<clean_type> )
                ? DSequentialKind::array_like

            // bidirectional but not contiguous
            : ( is_bidirectional_iterable_v<clean_type> &&
                !has_data_accessor_v<clean_type> )
                ? DSequentialKind::list_like

            // forward-only
            : ( is_forward_iterable_v<clean_type> &&
                !is_bidirectional_iterable_v<clean_type> )
                ? DSequentialKind::forward_list_like

            // random-access but not contiguous (deque pattern)
            : ( is_random_access_iterable_v<clean_type> &&
                !has_data_accessor_v<clean_type> )
                ? DSequentialKind::deque_like

            : DSequentialKind::none;
    };

NS_END  // internal

template<typename Type>
struct sequential_kind
{
    static constexpr DSequentialKind value =
        internal::DSequentialKindHelper<Type>::value;
};

template<typename Type>
inline constexpr DSequentialKind sequential_kind_v =
    sequential_kind<Type>::value;


//==============================================================================
// 2.  DSequentialBase (CRTP)
//==============================================================================
// Provides order-dependent operations for any sequential
// container.  The derived class must expose:
//   - begin() / end()
//   - size()
// Optional for full functionality:
//   - operator[] (for positional access)
//   - push_back / insert (for mutable operations)

template<typename Derived>
class DSequentialBase
{
protected:
    DSequentialBase() = default;

    ~DSequentialBase() = default;

private:
    Derived& m_self()
    {
        return static_cast<Derived&>(*this);
    }

    const Derived& m_self() const
    {
        return static_cast<const Derived&>(*this);
    }

public:
    // --- positional access ---
    //   decltype(auto), not a trailing decltype over Derived: a signature is
    // instantiated with the base, while Derived is still incomplete, and
    // std::begin of an incomplete type is an error; a deduced return type
    // waits for the body, which is instantiated only on a call.

    decltype(auto) front() const
    {
        return *std::begin(m_self());
    }

    decltype(auto) back() const
    {
        auto it = std::end(m_self());
        --it;

        return *it;
    }

    // nth
    //   returns iterator to the Nth element.
    auto nth(
        std::size_t _n
    ) const
    {
        auto it = std::begin(m_self());

        std::advance(it,
                     _n);

        return it;
    }

    // --- order predicates ---

    // is_sorted (default ordering)
    bool is_sorted() const
    {
        return std::is_sorted(std::begin(m_self()),
                              std::end(m_self()));
    }

    // is_sorted (custom comparator)
    template<typename Compare>
    bool is_sorted(
        Compare _cmp
    ) const
    {
        return std::is_sorted(std::begin(m_self()),
                              std::end(m_self()),
                              _cmp);
    }

    // is_palindrome
    //   true if the sequence reads the same forwards and backwards.
    bool is_palindrome() const
    {
        auto fwd = std::begin(m_self());
        auto rev = std::end(m_self());

        if (fwd == rev)
        {
            return true;
        }

        --rev;

        while (fwd != rev)
        {
            if (!(*fwd == *rev))
            {
                return false;
            }

            ++fwd;

            if (fwd == rev)
            {
                break;
            }

            --rev;
        }

        return true;
    }

    // --- mutating order operations --- These modify the derived container
    // in-place.

    // reverse
    void reverse()
    {
        std::reverse(std::begin(m_self()),
                     std::end(m_self()));

        return;
    }

    // rotate_left
    //   rotates elements left by _n positions.
    void rotate_left(
        std::size_t _n
    )
    {
        const std::size_t sz = m_self().size();

        // no place to turn an empty container to
        if (sz == 0)
        {
            return;
        }

        auto bg = std::begin(m_self());

        std::advance(bg,
                     _n % sz);

        std::rotate(std::begin(m_self()),
                    bg,
                    std::end(m_self()));

        return;
    }

    // rotate_right
    //   rotates elements right by _n positions.
    void rotate_right(
        std::size_t _n
    )
    {
        std::size_t sz = m_self().size();

        if (sz == 0)
        {
            return;
        }

        rotate_left(sz - (_n % sz));

        return;
    }

    // shift_left
    //   shifts elements left by _n, filling vacated positions with _fill,
    // which may be one of them.
    template<typename Value>
    void shift_left(
        std::size_t  _n,
        const Value& _fill
    )
    {
        std::size_t sz = m_self().size();

        if (_n >= sz)
        {
            std::fill(std::begin(m_self()),
                      std::end(m_self()),
                      _fill);

            return;
        }

        // nothing moves, and none is moved into itself
        if (_n == 0)
        {
            return;
        }

        // before the elements move
        const auto fill = _fill;

        auto src = std::begin(m_self());
        std::advance(src,
                     _n);

        // where the elements end now, past the last one moved
        auto tail = std::move(src,
                              std::end(m_self()),
                              std::begin(m_self()));

        std::fill(tail,
                  std::end(m_self()),
                  fill);

        return;
    }

    // shift_right
    //   shifts elements right by _n, filling vacated positions with _fill,
    // which may be one of them. Needs iterators that go back.
    template<typename Value>
    void shift_right(
        std::size_t  _n,
        const Value& _fill
    )
    {
        std::size_t sz = m_self().size();

        if (_n >= sz)
        {
            std::fill(std::begin(m_self()),
                      std::end(m_self()),
                      _fill);

            return;
        }

        // nothing moves, and none is moved into itself
        if (_n == 0)
        {
            return;
        }

        // before the elements move
        const auto fill = _fill;

        auto dst = std::end(m_self());
        auto src = std::end(m_self());
        std::advance(src,
                     -static_cast<std::ptrdiff_t>(_n));

        std::move_backward(std::begin(m_self()),
                           src,
                           dst);

        auto head = std::begin(m_self());
        std::advance(head,
                     _n);

        std::fill(std::begin(m_self()),
                  head,
                  fill);

        return;
    }
};


//==============================================================================
// 3.  FREE-FUNCTION ORDER ALGORITHMS
//==============================================================================
// Non-member algorithms that work on any sequential
// container.

// starts_with
//   function: true if _container begins with _prefix.
template<typename Container,
         typename Prefix>
inline
typename std::enable_if<
    ( is_sequential_container_v<Container> &&
      is_sequential_container_v<Prefix> ),
    bool
>::type
starts_with(
    const Container& _container,
    const Prefix&    _prefix
)
{
    auto c_it  = std::begin(_container);
    auto c_end = std::end(_container);
    auto p_it  = std::begin(_prefix);
    auto p_end = std::end(_prefix);

    for (; p_it != p_end; ++c_it, ++p_it)
    {
        if ( (c_it == c_end) ||
             (!(*c_it == *p_it)) )
        {
            return false;
        }
    }

    return true;
}

// ends_with
//   function: true if _container ends with _suffix. Requires bidirectional
// iteration.
template<typename Container,
         typename Suffix>
inline
typename std::enable_if<
    ( is_sequential_container_v<Container> &&
      is_sequential_container_v<Suffix> ),
    bool
>::type
ends_with(
    const Container& _container,
    const Suffix&    _suffix
)
{
    auto c_sz = _container.size();
    auto s_sz = _suffix.size();

    if (s_sz > c_sz)
    {
        return false;
    }

    auto c_it = std::begin(_container);
    std::advance(c_it,
                 c_sz - s_sz);

    auto s_it = std::begin(_suffix);

    for (;
         s_it != std::end(_suffix);
         ++c_it, ++s_it)
    {
        if (!(*c_it == *s_it))
        {
            return false;
        }
    }

    return true;
}

// contains_subsequence
//   function: true if _sub appears as a contiguous subsequence within
// _container.
template<typename Container,
         typename Sub>
inline
typename std::enable_if<
    ( is_sequential_container_v<Container> &&
      is_sequential_container_v<Sub> ),
    bool
>::type
contains_subsequence(
    const Container& _container,
    const Sub&       _sub
)
{
    return (std::search(std::begin(_container),
                        std::end(_container),
                        std::begin(_sub),
                        std::end(_sub)) != std::end(_container));
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_SEQUENTIAL_CONTAINER_HPP
