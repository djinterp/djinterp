/*******************************************************************************
* djinterp [re_std]                                          string_internal.hpp
*
* What basic_string is made of:
*   the report of a string too long; what a string asks of its allocator, at
* every level; the head of a string, which holds its allocator and the pointer
* to the room it has from it; and the traits by which a member picks what it
* takes.
*
*   THE ALLOCATOR TAKES NO ROOM where it holds nothing: it is the head's base,
* as long as it may be one.
*
*   A MEMBER PICKS ITS ARGUMENTS ALIKE AT EVERY LEVEL: string_takes_view tells
* what converts to a view from what is a null-terminated string, and below
* C++11, where is_convertible cannot, it goes by the size of what an overload
* returns.
*
* HOW TO USE
* ----------
*   A header of re_std's <string> includes this one; a program has no need to.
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
* requires:  C++98 <--> C++26
* path:      /inc/re_std/cpp/string/string_internal.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT GOES WRONG
    ---------------
2.  THE ALLOCATOR
    -------------
3.  THE HEAD
    --------
4.  WHAT A MEMBER TAKES
    -------------------
*/

#ifndef RE_STD_STRING_INTERNAL_HPP
#define RE_STD_STRING_INTERNAL_HPP 1

// re_std
#include "../../config.hpp"                      // RE_STD_* configuration
#include "../iterator/distance.hpp"              // distance
#include "../iterator/iterator_traits.hpp"       // iterator_traits, the tags
#include "../string_view/basic_string_view.hpp"  // basic_string_view
#include "../type_traits/enable_if.hpp"          // enable_if
#include "../utility/swap.hpp"                   // swap

#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    // re_std
    #include "../memory/allocator_traits.hpp"     // allocator_traits
    #include "../memory/to_address.hpp"           // to_address
    #include "../ranges/input_range.hpp"          // input_range
    #include "../ranges/ranges_access.hpp"        // begin
    #include "../type_traits/is_convertible.hpp"  // is_convertible
    #include "../type_traits/is_empty.hpp"        // is_empty
    #include "../type_traits/is_final.hpp"        // is_final
    #include "../utility/declval.hpp"             // declval
#endif

// std
#include <cstddef>  // size_t

#if RE_STD_HAS_EXCEPTIONS
    // std
    #include <stdexcept>  // length_error
#else
    // std
    #include <cstdlib>  // abort
#endif


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  WHAT GOES WRONG
//==============================================================================

    /**
     * @brief Reports a string longer than one can be.
     *
     * @warning With exceptions off it aborts the program.
     *
     * @param[in] _message  the member that was asked for it.
     * @throws std::length_error.
     */
    inline
    void
    string_throw_length_error(
        const char* _message
    )
    {
        #if RE_STD_HAS_EXCEPTIONS
            throw std::length_error(_message);
        #else
            static_cast<void>(_message);
            std::abort();
        #endif
    }


//==============================================================================
// 2.  THE ALLOCATOR
//==============================================================================

    // string_memory
    //   trait: what a string asks of its allocator: allocator_traits from
    // C++11, and the allocator itself below, where that is not there.
    template<typename Allocator>
    struct string_memory
    {
#if RE_STD_LANG_IS_CPP11_OR_HIGHER

        // traits
        //   type: the allocator's traits.
        typedef allocator_traits<Allocator> traits;

        // pointer
        //   type: what the allocator gives.
        typedef typename traits::pointer pointer;

        // const_pointer
        //   type: the same, to const.
        typedef typename traits::const_pointer const_pointer;

        // size_type
        //   type: a count of characters.
        typedef typename traits::size_type size_type;

        // difference_type
        //   type: the places from one character to another.
        typedef typename traits::difference_type difference_type;

        // follows_copy
        //   constant: whether copy assignment takes the source's allocator.
        static const bool follows_copy =
            traits::propagate_on_container_copy_assignment::value;

        // follows_move
        //   constant: whether move assignment takes the source's allocator.
        static const bool follows_move =
            traits::propagate_on_container_move_assignment::value;

        // follows_swap
        //   constant: whether swap swaps the allocators.
        static const bool follows_swap =
            traits::propagate_on_container_swap::value;

        // always_equal
        //   constant: whether any two of the allocators are equal.
        static const bool always_equal = traits::is_always_equal::value;

        /**
         * @brief Gets room for characters.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _count      how many characters.
         * @return the room.
         */
        static RE_STD_CONSTEXPR_CPP20
        pointer
        take(
            Allocator& _allocator,
            size_type  _count
        )
        {
            return traits::allocate(_allocator,
                                    _count);
        }

        /**
         * @brief Gives room back.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _at         the room.
         * @param[in]     _count      how many characters it was asked for.
         */
        static RE_STD_CONSTEXPR_CPP20
        void
        give(
            Allocator& _allocator,
            pointer    _at,
            size_type  _count
        ) RE_STD_NOEXCEPT
        {
            traits::deallocate(_allocator,
                               _at,
                               _count);
        }

        /**
         * @brief Finds the most characters the allocator can give.
         *
         * @param[in] _allocator  the allocator.
         * @return the count.
         */
        static RE_STD_CONSTEXPR_CPP20
        size_type
        most(
            const Allocator& _allocator
        ) RE_STD_NOEXCEPT
        {
            return traits::max_size(_allocator);
        }

        /**
         * @brief Finds the allocator of a copy of a string.
         *
         * @param[in] _allocator  the allocator of the string.
         * @return the allocator.
         */
        static RE_STD_CONSTEXPR_CPP20
        Allocator
        for_copy(
            const Allocator& _allocator
        )
        {
            return traits::select_on_container_copy_construction(_allocator);
        }

#else

        // pointer
        //   type: what the allocator gives.
        typedef typename Allocator::pointer pointer;

        // const_pointer
        //   type: the same, to const.
        typedef typename Allocator::const_pointer const_pointer;

        // size_type
        //   type: a count of characters.
        typedef typename Allocator::size_type size_type;

        // difference_type
        //   type: the places from one character to another.
        typedef typename Allocator::difference_type difference_type;

        // follows_copy
        //   constant: false: an assignment keeps the target's allocator.
        static const bool follows_copy = false;

        // follows_move
        //   constant: false.
        static const bool follows_move = false;

        // follows_swap
        //   constant: true: the storage goes, and its allocator with it.
        static const bool follows_swap = true;

        // always_equal
        //   constant: false: the allocators are asked.
        static const bool always_equal = false;

        /**
         * @brief Gets room for characters.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _count      how many characters.
         * @return the room.
         */
        static
        pointer
        take(
            Allocator& _allocator,
            size_type  _count
        )
        {
            return _allocator.allocate(_count);
        }

        /**
         * @brief Gives room back.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _at         the room.
         * @param[in]     _count      how many characters it was asked for.
         */
        static
        void
        give(
            Allocator& _allocator,
            pointer    _at,
            size_type  _count
        )
        {
            _allocator.deallocate(_at,
                                  _count);
        }

        /**
         * @brief Finds the most characters the allocator can give.
         *
         * @param[in] _allocator  the allocator.
         * @return the count.
         */
        static
        size_type
        most(
            const Allocator& _allocator
        )
        {
            return _allocator.max_size();
        }

        /**
         * @brief Finds the allocator of a copy of a string.
         *
         * @param[in] _allocator  the allocator of the string.
         * @return the allocator.
         */
        static
        Allocator
        for_copy(
            const Allocator& _allocator
        )
        {
            return _allocator;
        }

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER
    };

    // string_follow
    //   class: what is done to an allocator that stays with its string:
    // nothing.
    template<bool Follows>
    struct string_follow
    {
        /**
         * @brief Leaves the allocator as it is.
         */
        template<typename Allocator>
        static RE_STD_CONSTEXPR_CPP20
        void
        copy(
            Allocator&,
            const Allocator&
        ) RE_STD_NOEXCEPT
        {}

        /**
         * @brief Leaves the allocators as they are.
         */
        template<typename Allocator>
        static RE_STD_CONSTEXPR_CPP20
        void
        swap(
            Allocator&,
            Allocator&
        ) RE_STD_NOEXCEPT
        {}
    };

    // string_follow<true>
    //   class: what is done to an allocator that goes with the characters.
    template<>
    struct string_follow<true>
    {
        /**
         * @brief Copies an allocator.
         *
         * @param[out] _to    the target's.
         * @param[in]  _from  the source's.
         */
        template<typename Allocator>
        static RE_STD_CONSTEXPR_CPP20
        void
        copy(
            Allocator&       _to,
            const Allocator& _from
        )
        {
            _to = _from;
        }

        /**
         * @brief Swaps two allocators.
         *
         * @param[in,out] _first   one.
         * @param[in,out] _second  the other.
         */
        template<typename Allocator>
        static RE_STD_CONSTEXPR_CPP20
        void
        swap(
            Allocator& _first,
            Allocator& _second
        )
        {
            using re_std::swap;

            swap(_first, _second);
        }
    };


//==============================================================================
// 3.  THE HEAD
//==============================================================================

    // string_can_derive
    //   trait: whether an allocator may be a base, where it takes no room if it
    // has no members.
    template<typename Allocator>
    struct string_can_derive
    {
        // value
        //   constant: true, unless the allocator holds something or is final.
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
        static const bool value = ( (is_empty<Allocator>::value) &&
                                    (!is_final<Allocator>::value) );
#else
        static const bool value = true;
#endif
    };

    // string_head
    //   class: a string's allocator, and the pointer to what it has from it.
    template<typename Allocator,
             typename Pointer,
             bool     Derives = string_can_derive<Allocator>::value>
    struct string_head
        : Allocator
    {
        // away
        //   the room the allocator gave; null while the string holds its
        // characters itself.
        Pointer away;

        /**
         * @brief Makes a head with a new allocator, and no room.
         */
        RE_STD_CONSTEXPR_CPP20
        string_head()
            : Allocator(),
              away()
        {}

        /**
         * @brief Makes a head with an allocator, and no room.
         *
         * @param[in] _allocator  the allocator.
         */
        RE_STD_CONSTEXPR_CPP20 explicit
        string_head(
            const Allocator& _allocator
        )
            : Allocator(_allocator),
              away()
        {}

        /**
         * @brief Gives the allocator.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        Allocator&
        memory() RE_STD_NOEXCEPT
        {
            return *this;
        }

        /**
         * @brief Gives the allocator.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        const Allocator&
        memory() const RE_STD_NOEXCEPT
        {
            return *this;
        }
    };

    // string_head<Allocator, Pointer, false>
    //   class: the same, for an allocator that is no base.
    template<typename Allocator,
             typename Pointer>
    struct string_head<Allocator, Pointer, false>
    {
        // own
        //   the allocator.
        Allocator own;

        // away
        //   the room the allocator gave, or null.
        Pointer away;

        /**
         * @brief Makes a head with a new allocator, and no room.
         */
        RE_STD_CONSTEXPR_CPP20
        string_head()
            : own(),
              away()
        {}

        /**
         * @brief Makes a head with an allocator, and no room.
         *
         * @param[in] _allocator  the allocator.
         */
        RE_STD_CONSTEXPR_CPP20 explicit
        string_head(
            const Allocator& _allocator
        )
            : own(_allocator),
              away()
        {}

        /**
         * @brief Gives the allocator.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        Allocator&
        memory() RE_STD_NOEXCEPT
        {
            return own;
        }

        /**
         * @brief Gives the allocator.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR_CPP20
        const Allocator&
        memory() const RE_STD_NOEXCEPT
        {
            return own;
        }
    };

    /**
     * @brief Gives the address a pointer holds.
     *
     * @param[in] _at  the pointer.
     * @return it.
     */
    template<typename Type>
    RE_STD_CONSTEXPR
    Type*
    string_address(
        Type* _at
    ) RE_STD_NOEXCEPT
    {
        return _at;
    }

    /**
     * @brief Gives the address an allocator's own kind of pointer holds.
     *
     * @param[in] _at  the pointer; not null.
     * @return the address.
     */
    template<typename Pointer>
    RE_STD_CONSTEXPR_CPP20
    typename iterator_traits<Pointer>::value_type*
    string_address(
        const Pointer& _at
    )
    {
        #if RE_STD_LANG_IS_CPP11_OR_HIGHER
            return re_std::to_address(_at);
        #else
            return &*_at;
        #endif
    }


//==============================================================================
// 4.  WHAT A MEMBER TAKES
//==============================================================================

    // string_takes_view
    //   trait: whether a member that takes "anything that converts to a view"
    // takes Type: it converts to one, and is not a null-terminated string,
    // which has members of its own.
#if RE_STD_LANG_IS_CPP11_OR_HIGHER
    template<typename Type,
             typename CharT,
             typename Traits>
    struct string_takes_view
    {
        // value
        //   constant: whether it does.
        static const bool value =
            ( (is_convertible<const Type&,
                              basic_string_view<CharT, Traits> >::value) &&
              (!is_convertible<const Type&, const CharT*>::value) );
    };
#else
    template<typename Type,
             typename CharT,
             typename Traits>
    struct string_takes_view
    {
    private:
        // yes, no
        //   types: two sizes to tell apart.
        typedef char yes;
        struct no { char room[2]; };

        // chosen where the argument converts, and where it does not
        static yes view_test(basic_string_view<CharT, Traits>);
        static no  view_test(...);
        static yes text_test(const CharT*);
        static no  text_test(...);

        static const Type& make();

    public:
        // value
        //   constant: whether it does.
        static const bool value =
            ( (sizeof(view_test(make())) == sizeof(yes)) &&
              (sizeof(text_test(make())) != sizeof(yes)) );
    };
#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

    // string_if_view
    //   trait: Result where a member takes Type as a view, and nothing
    // elsewhere.
    template<typename Type,
             typename CharT,
             typename Traits,
             typename Result = int>
    struct string_if_view
        : enable_if<string_takes_view<Type, CharT, Traits>::value, Result>
    {
    };

    // string_is_iterator
    //   trait: whether Type is an iterator: it has a category.
    template<typename Type>
    struct string_is_iterator
    {
    private:
        // yes, no
        //   types: two sizes to tell apart.
        typedef char yes;
        struct no { char room[2]; };

        // chosen where there is a category, and where there is none
        template<typename Iterator>
        static yes test(typename iterator_traits<Iterator>::iterator_category*);
        template<typename Iterator>
        static no  test(...);

    public:
        // value
        //   constant: whether it is.
        static const bool value = (sizeof(test<Type>(0)) == sizeof(yes));
    };

    // string_if_iterator
    //   trait: Result where Type is an iterator, and nothing elsewhere.
    template<typename Type,
             typename Result = int>
    struct string_if_iterator
        : enable_if<string_is_iterator<Type>::value, Result>
    {
    };

    /**
     * @brief Counts what two iterators have between them, where counting does
     *        not use it up.
     *
     * @param[in] _first  the first.
     * @param[in] _last   the end.
     * @return the count.
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    std::size_t
    string_distance(
        Iterator _first,
        Iterator _last,
        forward_iterator_tag
    )
    {
        return static_cast<std::size_t>(re_std::distance(_first,
                                                         _last));
    }

    /**
     * @brief Counts nothing, for iterators that can be walked once.
     *
     * @return 0: not known.
     */
    template<typename Iterator>
    RE_STD_CONSTEXPR_CPP20
    std::size_t
    string_distance(
        Iterator,
        Iterator,
        input_iterator_tag
    )
    {
        return 0;
    }

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // string_if_range
    //   trait: Result where Range is a range whose elements convert to CharT,
    // and nothing elsewhere: here, where it is no range.
    template<typename Range,
             typename CharT,
             typename Result = int,
             bool     IsRange = input_range<Range>::value>
    struct string_if_range
    {
    };

    // string_if_range<Range, CharT, Result, true>
    //   trait: Result where the range's elements convert.
    template<typename Range,
             typename CharT,
             typename Result>
    struct string_if_range<Range, CharT, Result, true>
        : enable_if
          <
              is_convertible
              <
                  decltype(*ranges::begin(re_std::declval<Range&>())),
                  CharT
              >::value,
              Result
          >
    {
    };

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER

}  // internal

}  // re_std


#endif  // RE_STD_STRING_INTERNAL_HPP
