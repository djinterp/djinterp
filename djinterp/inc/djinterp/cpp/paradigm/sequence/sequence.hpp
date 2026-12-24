/*******************************************************************************
* djinterp [paradigm]                                               sequence.hpp
*
* An ordered, linear sequence of elements.
*   A sequence is the simplest composite type in the container framework: a
* contiguous, ordered collection of elements of a single type. It is the
* backbone of path operations - a path is just a sequence of components where
* consecutive elements have a parent-child relationship.
*   Sequences are type-agnostic: string paths, integer keys, node indices, bit
* patterns, and arbitrary payloads are all expressible as DSequence<T>. The only
* requirement on T is copyability.
*   Contents:
*   - sequence              ordered, contiguous collection of T
*   - make_sequence         factory functions
*
* HOW TO USE
* ----------
*   Include it, and build a sequence from a list or from its elements:
*
*   // string path components
*   DSequence<DComponentView> sp = {cv("src"), cv("main.cpp")};
*   // radix tree keys
*   DSequence<uint8_t> rp = {0x01, 0x0A, 0xFF};
*   // node index chain
*   DSequence<node_id> np = {0, 3, 7, 12};
*   // variadic construction (compile-time type-checked)
*   auto s = DSequence<int>(1, 2, 3, 4, 5);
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
* path:      /inc/djinterp/cpp/paradigm/sequence/sequence.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.10
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL TRAITS
    ---------------
2.  SEQUENCE
    --------
    1.  construction
    2.  element access
    3.  capacity
    4.  iteration
    5.  modification
    6.  subsequence
    7.  comparison
    8.  conversion
3.  FACTORIES
    ---------
*/

#ifndef DJINTERP_PARADIGM_SEQUENCE_HPP
#define DJINTERP_PARADIGM_SEQUENCE_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>           // std::size_t, std::ptrdiff_t
#include <initializer_list>  // std::initializer_list
#include <iterator>          // std::iterator_traits
#include <type_traits>       // std::enable_if, std::is_convertible
#include <vector>            // std::vector
// djinterp
#include "../../djinterp.hpp"          // framework root
#include "../../meta/type_traits.hpp"  // conjunction, void_t
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // fixed-width integers


NS_DJINTERP


//==============================================================================
// 1.  INTERNAL TRAITS
//==============================================================================

NS_INTERNAL

    // is_sequence_source_iterator
    //   trait: true when Iterator is an iterator (std::iterator_traits names
    // its category) whose dereference converts to Type - what sequence's
    // iterator-pair constructor reads. Two elements (two std::strings, two
    // ints) are not such a pair, so they go to the variadic constructor.
    template<typename Iterator,
             typename Type,
             typename = void>
    struct is_sequence_source_iterator : std::false_type
    {};

    template<typename Iterator,
             typename Type>
    struct is_sequence_source_iterator<Iterator, Type, void_t<
        typename std::iterator_traits<Iterator>::iterator_category,
        decltype(*std::declval<Iterator&>())>>
        : std::is_convertible<decltype(*std::declval<Iterator&>()), Type>
    {};

NS_END  // internal


//==============================================================================
// 2.  SEQUENCE
//==============================================================================

// DSequence
//   class: an ordered, contiguous collection of elements of
// type Type.  Provides value semantics with move support.
//
//   A sequence represents the abstract concept of a linear
// ordering of elements.  In the path context, consecutive
// elements are interpreted as parent->child relationships.
// Outside the path context, a sequence is simply an ordered collection.
//
//   The type parameter Type must be copy-constructible.
// Equality comparison of sequences requires Type to support operator==.
template<typename Type>
class DSequence
{
public:
    using value_type      = Type;
    using size_type       = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference       = Type&;
    using const_reference = const Type&;
    using pointer         = Type*;
    using const_pointer   = const Type*;
    using iterator        = typename std::vector<Type>::iterator;
    using const_iterator  = typename std::vector<Type>::const_iterator;

    // 2.1    construction
    //--------------------------------------------------------------------------
    // DSequence (default)
    /**
     * @brief Constructs an empty sequence.
     */
    DSequence()
    {}

    // DSequence (variadic)
    /**
     * @brief Constructs a sequence from a list of elements.
     *
     * @param[in] _args  the elements, each of the element type.
     *
     * All arguments must be the element type Type. SFINAE prevents this
     * overload from matching pointer+count or iterator pair calls.
     */
    template<typename... Args,
             typename = typename std::enable_if<
                 ( (sizeof...(Args) > 0) &&
                   conjunction<std::is_same<Args, Type>...>::value )>::type>
    explicit DSequence(
        Args... _args
    )
        : m_data{_args...}
    {}

    // DSequence (initializer_list)
    /**
     * @brief Constructs a sequence from a brace-enclosed list.
     *
     * @param[in] _init  the elements.
     */
    DSequence(
        std::initializer_list<Type> _init
    )
        : m_data(_init)
    {}

    // DSequence (iterator pair)
    /**
     * @brief Constructs a sequence from a range [_begin, _end).
     *
     * @param[in] _begin  the range's first element.
     * @param[in] _end    one past the range's last element.
     *
     * Viable only for an iterator whose elements convert to Type:
     * unconstrained, it was the better match for any two arguments of one type,
     * so two std::strings reached std::vector's range constructor and did not
     * compile, and two ints would have been read as a range.
     */
    template<typename Iterator,
             typename = typename std::enable_if<
                 internal::is_sequence_source_iterator<Iterator,
                                                       Type>::value>::type>
    DSequence(
        Iterator _begin,
        Iterator _end
    )
        : m_data(_begin,
                 _end)
    {}

    // DSequence (pointer + count)
    /**
     * @brief Constructs a sequence from a contiguous array.
     *
     * @param[in] _data   the array's first element.
     * @param[in] _count  how many elements.
     */
    DSequence(
        const Type* _data,
        size_type    _count
    )
        : m_data(_data,
                 _data + _count)
    {}

    // DSequence (vector move)
    /**
     * @brief Constructs a sequence by taking ownership of a vector.
     *
     * @param[in] _vec  the vector, moved from.
     */
    explicit DSequence(
        std::vector<Type>&& _vec
    )
        : m_data(static_cast<std::vector<Type>&&>(_vec))
    {}

    // DSequence (vector copy)
    /**
     * @brief Constructs a sequence by copying a vector.
     *
     * @param[in] _vec  the vector, copied.
     */
    explicit DSequence(
        const std::vector<Type>& _vec
    )
        : m_data(_vec)
    {}

    // DSequence (count + value fill)
    /**
     * @brief Constructs a sequence with _count copies of _value.
     *
     * @param[in] _count  how many copies.
     * @param[in] _value  the element to copy.
     */
    DSequence(
        size_type _count,
        const Type& _value
    )
        : m_data(_count,
                 _value)
    {}

    // 2.2    element access
    //--------------------------------------------------------------------------
    // operator[]
    /**
     * @brief A reference to the element at _index.
     *
     * @param[in] _index  the element's index; must be below size().
     * @return a reference to the element at _index.
     */
    reference operator[](
        size_type _index
    )
    {
        return m_data[_index];
    }

    // operator[] (const)
    /**
     * @brief A const reference to the element at _index.
     *
     * @param[in] _index  the element's index; must be below size().
     * @return a const reference to the element at _index.
     */
    const_reference operator[](
        size_type _index
    ) const
    {
        return m_data[_index];
    }

    // front
    /**
     * @brief A reference to the first element.
     *
     * @return a reference to the first element.
     */
    reference front()
    {
        return m_data.front();
    }

    // front (const)
    /**
     * @brief A const reference to the first element.
     *
     * @return a const reference to the first element.
     */
    const_reference front() const
    {
        return m_data.front();
    }

    // back
    /**
     * @brief A reference to the last element.
     *
     * @return a reference to the last element.
     */
    reference back()
    {
        return m_data.back();
    }

    // back (const)
    /**
     * @brief A const reference to the last element.
     *
     * @return a const reference to the last element.
     */
    const_reference back() const
    {
        return m_data.back();
    }

    // data
    /**
     * @brief A pointer to the underlying contiguous storage.
     *
     * @return a pointer to the underlying contiguous storage.
     */
    const_pointer data() const
    {
        return m_data.data();
    }

    // data (mutable)
    /**
     * @brief A mutable pointer to the underlying storage.
     *
     * @return a mutable pointer to the underlying storage.
     */
    pointer data()
    {
        return m_data.data();
    }

    // 2.3    capacity
    //--------------------------------------------------------------------------
    // size
    /**
     * @brief The number of elements.
     *
     * @return the number of elements.
     */
    size_type size() const
    {
        return m_data.size();
    }

    // empty
    /**
     * @brief Whether the sequence contains no elements.
     *
     * @return `true` if the sequence contains no elements.
     */
    bool empty() const
    {
        return m_data.empty();
    }

    // 2.4    iteration
    //--------------------------------------------------------------------------
    // begin
    /**
     * @brief An iterator to the first element.
     *
     * @return an iterator to the first element.
     */
    iterator begin()
    {
        return m_data.begin();
    }

    // begin (const)
    /**
     * @brief A const iterator to the first element.
     *
     * @return a const iterator to the first element.
     */
    const_iterator begin() const
    {
        return m_data.begin();
    }

    // end
    /**
     * @brief An iterator past the last element.
     *
     * @return an iterator past the last element.
     */
    iterator end()
    {
        return m_data.end();
    }

    // end (const)
    /**
     * @brief A const iterator past the last element.
     *
     * @return a const iterator past the last element.
     */
    const_iterator end() const
    {
        return m_data.end();
    }

    // cbegin
    /**
     * @brief A const iterator to the first element.
     *
     * @return a const iterator to the first element.
     */
    const_iterator cbegin() const
    {
        return m_data.cbegin();
    }

    // cend
    /**
     * @brief A const iterator past the last element.
     *
     * @return a const iterator past the last element.
     */
    const_iterator cend() const
    {
        return m_data.cend();
    }

    // 2.5    modification
    //--------------------------------------------------------------------------
    // push_back
    /**
     * @brief Appends an element to the end.
     *
     * @param[in] _value  the element.
     */
    void push_back(
        const Type& _value
    )
    {
        m_data.push_back(_value);

        return;
    }

    // push_back (move)
    /**
     * @brief Appends an element by move to the end.
     *
     * @param[in] _value  the element.
     */
    void push_back(
        Type&& _value
    )
    {
        m_data.push_back(
            static_cast<Type&&>(_value));

        return;
    }

    // append
    /**
     * @brief Appends another sequence to the end.
     *
     * @param[in] _other  the sequence to append; may be this one.
     */
    void append(
        const DSequence& _other
    )
    {
        // a range into m_data itself breaks std::vector::insert's
        // precondition: a reallocating insert moves the very elements it
        // reads, so the appended half came back moved-from. Appending a
        // sequence to itself copies it first.
        if (&_other == this)
        {
            const std::vector<Type> copy(m_data);

            m_data.insert(m_data.end(),
                          copy.begin(),
                          copy.end());

            return;
        }

        m_data.insert(
            m_data.end(),
            _other.m_data.begin(),
            _other.m_data.end());

        return;
    }

    // clear
    /**
     * @brief Removes all elements.
     */
    void clear()
    {
        m_data.clear();

        return;
    }

    // reserve
    /**
     * @brief Pre-allocates storage for _count elements.
     *
     * @param[in] _count  how many elements to make room for.
     */
    void reserve(
        size_type _count
    )
    {
        m_data.reserve(_count);

        return;
    }

    // resize
    /**
     * @brief Resizes the sequence to _count elements.
     *
     * @param[in] _count  the new number of elements.
     */
    void resize(
        size_type _count
    )
    {
        m_data.resize(_count);

        return;
    }

    // 2.6    subsequence
    //--------------------------------------------------------------------------
    // sub
    /**
     * @brief A new sequence from [_offset, _offset+_count).
     *
     * @param[in] _offset  the first element's index.
     * @param[in] _count   how many elements; the range must lie within the
     *                     sequence.
     * @return a new sequence from [_offset, _offset+_count).
     */
    DSequence sub(
        size_type _offset,
        size_type _count
    ) const
    {
        return DSequence(
            m_data.data() + _offset,
            _count);
    }

    // head
    /**
     * @brief The first _count elements.
     *
     * @param[in] _count  how many; at most size().
     * @return the first _count elements.
     */
    DSequence head(
        size_type _count
    ) const
    {
        return sub(0,
                   _count);
    }

    // tail
    /**
     * @brief The last _count elements.
     *
     * @param[in] _count  how many; at most size().
     * @return the last _count elements.
     */
    DSequence tail(
        size_type _count
    ) const
    {
        return sub(m_data.size() - _count,
                   _count);
    }

    // 2.7    comparison
    //--------------------------------------------------------------------------
    // operator==
    /**
     * @brief Whether both sequences have the same size and all elements compare
     *        equal.
     *
     * @param[in] _a  one sequence.
     * @param[in] _b  the other.
     * @return `true` if both sequences have the same size and all elements
     *         compare equal.
     */
    friend
    bool operator==(
        const DSequence& _a,
        const DSequence& _b
    )
    {
        if (_a.m_data.size() != _b.m_data.size())
        {
            return false;
        }

        // element-wise comparison.
        for (size_type i = 0; i < _a.m_data.size(); ++i)
        {
            if (!(_a.m_data[i] == _b.m_data[i]))
            {
                return false;
            }
        }

        return true;
    }

    // operator!=
    /**
     * @brief Whether the sequences differ.
     *
     * @param[in] _a  one sequence.
     * @param[in] _b  the other.
     * @return `true` if the sequences differ.
     */
    friend
    bool operator!=(
        const DSequence& _a,
        const DSequence& _b
    )
    {
        return !(_a == _b);
    }

    // 2.8    conversion
    //--------------------------------------------------------------------------
    // vec
    /**
     * @brief A const reference to the underlying vector.
     *
     * @return a const reference to the underlying vector.
     */
    const std::vector<Type>& vec() const
    {
        return m_data;
    }

    // release
    /**
     * @brief Moves the underlying vector out, leaving the sequence empty.
     *
     * @return the vector that held the elements.
     */
    std::vector<Type> release()
    {
        return static_cast<std::vector<Type>&&>(m_data);
    }

private:
    std::vector<Type> m_data;
};


//==============================================================================
// 3.  FACTORIES
//==============================================================================

// make_sequence (variadic)
/**
 * @brief Creates a sequence from a list of elements.
 *
 * @param[in] _args  the elements, each of the element type.
 * @return the new sequence.
 */
template<typename    Type,
         typename... Args>
DSequence<Type>
make_sequence(
    Args... _args
)
{
    return DSequence<Type>(_args...);
}

// make_sequence (pointer + count)
/**
 * @brief Creates a sequence from a contiguous array.
 *
 * @param[in] _data   the array's first element.
 * @param[in] _count  how many elements.
 * @return the new sequence.
 */
template<typename Type>
DSequence<Type>
make_sequence(
    const Type* _data,
    std::size_t _count
)
{
    return DSequence<Type>(_data, _count);
}

// make_sequence (C array)
/**
 * @brief Creates a sequence from a C array.
 *
 * @param[in] _arr  the array.
 * @return the new sequence.
 */
template<typename    Type,
         std::size_t N>
DSequence<Type>
make_sequence(
    const Type (&_arr)[N]
)
{
    return DSequence<Type>(_arr, N);
}

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_PARADIGM_SEQUENCE_HPP
