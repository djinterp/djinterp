/*******************************************************************************
* djinterp [re_std]                                        container_objects.hpp
*
*   What the suites of re_std's containers put into them: objects that are
* counted and that may throw, allocators that know what they gave and that may
* refuse, a container that asks for no room, and numbers that are the same at
* every run.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/re_std/cpp/containers/container_objects.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ELEMENTS
    --------
2.  ALLOCATORS
    ----------
3.  A CONTAINER
    -----------
4.  NUMBERS
    -------
*/

#ifndef RE_STD_CONTAINERS_CONTAINER_OBJECTS_HPP
#define RE_STD_CONTAINERS_CONTAINER_OBJECTS_HPP 1

// std
#include <cstddef>   // std::size_t, std::ptrdiff_t
#include <cstdlib>   // std::free, std::malloc
#include <cstring>   // std::memcpy
#include <iterator>  // std::input_iterator_tag
#include <new>       // placement new
#include <string>    // std::string
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
// re_std
#include "../../../../inc/re_std/config.hpp"  // RE_STD_* configuration
#include "../../../../inc/re_std/cpp/memory/allocator.hpp"  // allocator
#include "../../../../inc/re_std/cpp/type_traits/false_type.hpp"  // the type
#include "../../../../inc/re_std/cpp/type_traits/integral_constant.hpp"  // it


NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  ELEMENTS
//==============================================================================

// refusal
//   struct: what is thrown here, and by nothing else.
struct refusal
{};

// counted
//   class: an object of which it is known how many there are, how often one was
// copied or moved, and when the next copy or comparison throws.
class counted
{
public:
    // value
    //   what it is worth; -1 once it was moved from.
    int value;

    // a constructor for each way that one is made
    counted()
        : value(0)
    {
        ++alive();
    }

    counted(
        int _value
    )
        : value(_value)
    {
        ++alive();
    }

    counted(
        int _left,
        int _right
    )
        : value(_left * _right)
    {
        ++alive();
    }

    counted(
        const counted& _other
    )
        : value(_other.value)
    {
        lose_patience();
        ++copies();
        ++alive();
    }

    counted&
    operator=(
        const counted& _other
    )
    {
        lose_patience();
        ++copies();
        value = _other.value;

        return *this;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    counted(
        counted&& _other
    ) noexcept
        : value(_other.value)
    {
        ++moves();
        ++alive();
        _other.value = -1;
    }

    counted&
    operator=(
        counted&& _other
    ) noexcept
    {
        ++moves();
        value        = _other.value;
        _other.value = -1;

        return *this;
    }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    ~counted()
    {
        --alive();
    }

    friend
    bool
    operator==(
        const counted& _left,
        const counted& _right
    )
    {
        return (_left.value == _right.value);
    }

    friend
    bool
    operator<(
        const counted& _left,
        const counted& _right
    )
    {
        lose_patience();

        return (_left.value < _right.value);
    }

    // alive, copies, moves
    //   function: how many there are, and how many were copied and moved.
    static
    std::ptrdiff_t&
    alive()
    {
        static std::ptrdiff_t count = 0;

        return count;
    }

    static
    std::ptrdiff_t&
    copies()
    {
        static std::ptrdiff_t count = 0;

        return count;
    }

    static
    std::ptrdiff_t&
    moves()
    {
        static std::ptrdiff_t count = 0;

        return count;
    }

    // patience
    //   function: how many copies and comparisons there are till one throws;
    // less than 0 for never.
    static
    int&
    patience()
    {
        static int left = -1;

        return left;
    }

private:
    static
    void
    lose_patience()
    {
        if (patience() == 0)
        {
            patience() = -1;

            throw refusal();
        }

        if (patience() > 0)
        {
            --patience();
        }

        return;
    }
};

// once
//   class: an iterator of elements side by side that says they can be read but
// once.
template<typename Type>
class once
{
public:
    typedef std::input_iterator_tag iterator_category;
    typedef Type                    value_type;
    typedef std::ptrdiff_t          difference_type;
    typedef const Type*             pointer;
    typedef const Type&             reference;

    explicit
    once(
        const Type* _at
    )
        : m_at(_at)
    {}

    reference
    operator*() const
    {
        return *m_at;
    }

    pointer
    operator->() const
    {
        return m_at;
    }

    once&
    operator++()
    {
        ++m_at;

        return *this;
    }

    once
    operator++(
        int
    )
    {
        const once before(*this);

        ++m_at;

        return before;
    }

    friend
    bool
    operator==(
        const once& _left,
        const once& _right
    )
    {
        return (_left.m_at == _right.m_at);
    }

    friend
    bool
    operator!=(
        const once& _left,
        const once& _right
    )
    {
        return (_left.m_at != _right.m_at);
    }

private:
    const Type* m_at;
};

/**
 * @brief Makes an element of a number.
 *
 * @param[in] _number  the number, not negative.
 * @return the element.
 */
template<typename Type>
Type
make_element(
    int _number
)
{
    return static_cast<Type>(_number);
}

/**
 * @brief Makes a string of a number: some are short, and some are not.
 *
 * @param[in] _number  the number, not negative.
 * @return the string.
 */
template<>
inline
std::string
make_element<std::string>(
    int _number
)
{
    return std::string(static_cast<std::size_t>(_number % 40),
                       static_cast<char>('a' + (_number % 26)));
}

/**
 * @brief Makes a bit of a number.
 *
 * @param[in] _number  the number, not negative.
 * @return true for one in three.
 */
template<>
inline
bool
make_element<bool>(
    int _number
)
{
    return ((_number % 3) == 0);
}


//==============================================================================
// 2.  ALLOCATORS
//==============================================================================

// ledger
//   struct: what all allocators with a number have given, whatever it was for,
// and what they still may give.
struct ledger
{
    // left
    //   function: how many rooms are given till all others are refused; less
    // than 0 for no end.
    static
    int&
    left()
    {
        static int count = -1;

        return count;
    }

    // rooms, faults
    //   function: how many rooms are out, and how many were given back to
    // another allocator.
    static
    int&
    rooms()
    {
        static int count = 0;

        return count;
    }

    static
    int&
    faults()
    {
        static int count = 0;

        return count;
    }
};

// numbered
//   class: an allocator with a number. It takes back only what one of its
// number has given, and Follows says whether it goes with the elements.
template<typename Type,
         bool     Follows>
class numbered
{
public:
    typedef Type           value_type;
    typedef Type*          pointer;
    typedef const Type*    const_pointer;
    typedef Type&          reference;
    typedef const Type&    const_reference;
    typedef std::size_t    size_type;
    typedef std::ptrdiff_t difference_type;

    typedef re_std::integral_constant<bool, Follows>
        propagate_on_container_copy_assignment;
    typedef re_std::integral_constant<bool, Follows>
        propagate_on_container_move_assignment;
    typedef re_std::integral_constant<bool, Follows>
        propagate_on_container_swap;
    typedef re_std::false_type is_always_equal;

    template<typename Other>
    struct rebind
    {
        typedef numbered<Other, Follows> other;
    };

    // number
    //   what it is told from others by.
    int number;

    explicit
    numbered(
        int _number = 0
    )
        : number(_number)
    {}

    template<typename Other>
    numbered(
        const numbered<Other, Follows>& _other
    )
        : number(_other.number)
    {}

    Type*
    allocate(
        std::size_t _count
    )
    {
        if (ledger::left() == 0)
        {
            throw refusal();
        }

        if (ledger::left() > 0)
        {
            --ledger::left();
        }

        // the number stands after the elements
        const std::size_t size = _count * sizeof(Type);
        char* const       room =
            static_cast<char*>(std::malloc(size + sizeof(number)));

        std::memcpy(room + size,
                    &number,
                    sizeof(number));
        ++ledger::rooms();

        return static_cast<Type*>(static_cast<void*>(room));
    }

    void
    deallocate(
        Type*       _at,
        std::size_t _count
    )
    {
        void* const room  = _at;
        int         giver = 0;

        std::memcpy(&giver,
                    static_cast<char*>(room) + (_count * sizeof(Type)),
                    sizeof(giver));

        if (giver != number)
        {
            ++ledger::faults();
        }

        --ledger::rooms();
        std::free(room);

        return;
    }

    void
    construct(
        Type*       _at,
        const Type& _value
    )
    {
        ::new (static_cast<void*>(_at)) Type(_value);

        return;
    }

    void
    destroy(
        Type* _at
    )
    {
        _at->~Type();

        return;
    }

    std::size_t
    max_size() const
    {
        return static_cast<std::size_t>(-1) / sizeof(Type) / 2;
    }

    friend
    bool
    operator==(
        const numbered& _left,
        const numbered& _right
    )
    {
        return (_left.number == _right.number);
    }

    friend
    bool
    operator!=(
        const numbered& _left,
        const numbered& _right
    )
    {
        return (_left.number != _right.number);
    }
};

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// layered
//   class: an allocator that has its room from re_std's, in a constant
// expression too.
template<typename Type>
struct layered
{
    typedef Type value_type;

    constexpr
    layered() noexcept
    {}

    template<typename Other>
    constexpr
    layered(
        const layered<Other>&
    ) noexcept
    {}

    constexpr
    Type*
    allocate(
        std::size_t _count
    )
    {
        return re_std::allocator<Type>().allocate(_count);
    }

    constexpr
    void
    deallocate(
        Type*       _at,
        std::size_t _count
    ) noexcept
    {
        re_std::allocator<Type>().deallocate(_at,
                                             _count);

        return;
    }

    friend constexpr
    bool
    operator==(
        const layered&,
        const layered&
    ) noexcept
    {
        return true;
    }
};

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

/**
 * @brief Tests whether a container of numbers is as it was where it is refused
 *        room, however often it asks for some, and good for more afterwards.
 *
 * @param[in] _size   how many elements it has.
 * @param[in] _rooms  how many rooms it is given each time, too few for what it
 *                    is to hold.
 * @return true when it is.
 */
template<typename Container>
bool
endures(
    std::size_t _size,
    int         _rooms
)
{
    const std::size_t more = 5000;
    Container         list(_size,
                           7);
    const Container   was(list);

    for (int i = 0; i < 10; ++i)
    {
        bool is_refused = false;

        ledger::left() = _rooms;

        try
        {
            list.insert((i % 2 == 0) ? list.begin() : list.end(),
                        more,
                        i);
        }
        catch (const refusal&)
        {
            is_refused = true;
        }

        ledger::left() = -1;

        if ( (!is_refused) ||
             (!(list == was)) )
        {
            return false;
        }
    }

    list.push_back(8);

    return ( (list.size() == _size + 1) &&
             (list.back() == 8) );
}


//==============================================================================
// 3.  A CONTAINER
//==============================================================================

// fixed
//   class: a container that has the room for its elements in itself. It works
// in a constant expression from C++14 on, and has what the adaptors need of one
// and no more.
template<typename    Type,
         std::size_t Count>
class fixed
{
public:
    typedef Type        value_type;
    typedef Type&       reference;
    typedef const Type& const_reference;
    typedef std::size_t size_type;
    typedef Type*       iterator;

    RE_STD_CONSTEXPR_CPP14
    fixed()
        : m_items(),
          m_size(0)
    {}

    RE_STD_CONSTEXPR_CPP14
    bool
    empty() const
    {
        return (m_size == 0);
    }

    RE_STD_CONSTEXPR_CPP14
    size_type
    size() const
    {
        return m_size;
    }

    RE_STD_CONSTEXPR_CPP14
    iterator
    begin()
    {
        return m_items;
    }

    RE_STD_CONSTEXPR_CPP14
    iterator
    end()
    {
        return m_items + m_size;
    }

    RE_STD_CONSTEXPR_CPP14
    reference
    front()
    {
        return m_items[0];
    }

    RE_STD_CONSTEXPR_CPP14
    const_reference
    front() const
    {
        return m_items[0];
    }

    RE_STD_CONSTEXPR_CPP14
    reference
    back()
    {
        return m_items[m_size - 1];
    }

    RE_STD_CONSTEXPR_CPP14
    const_reference
    back() const
    {
        return m_items[m_size - 1];
    }

    RE_STD_CONSTEXPR_CPP14
    void
    push_back(
        const Type& _value
    )
    {
        m_items[m_size] = _value;
        ++m_size;

        return;
    }

    RE_STD_CONSTEXPR_CPP14
    void
    pop_back()
    {
        --m_size;

        return;
    }

    RE_STD_CONSTEXPR_CPP14
    void
    pop_front()
    {
        for (size_type i = 1; i < m_size; ++i)
        {
            m_items[i - 1] = m_items[i];
        }

        --m_size;

        return;
    }

private:
    Type      m_items[Count];
    size_type m_size;
};


//==============================================================================
// 4.  NUMBERS
//==============================================================================

// dice
//   class: numbers in no order, the same at every run.
class dice
{
public:
    explicit
    dice(
        unsigned long _seed
    )
        : m_state(_seed)
    {}

    // below
    //   function: the next number, below a limit.
    int
    below(
        std::size_t _limit
    )
    {
        m_state = ((m_state * 1103515245UL) + 12345UL) & 0x7FFFFFFFUL;

        return static_cast<int>((m_state >> 8) % _limit);
    }

private:
    unsigned long m_state;
};

NS_END  // testing
NS_END  // djinterp


#endif  // RE_STD_CONTAINERS_CONTAINER_OBJECTS_HPP
