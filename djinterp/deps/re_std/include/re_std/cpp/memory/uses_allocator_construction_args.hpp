/*******************************************************************************
* re_std [memory]                           uses_allocator_construction_args.hpp
*
* what an object is made of where it is to have an allocator:
*   uses_allocator_construction_args<T>(allocator, args...) is the tuple of
* arguments for a T that is made of args and takes its memory from allocator:
* the args alone where T takes none (uses_allocator), and otherwise with
* allocator_arg and the allocator before them, or with the allocator after them,
* whichever T has a constructor for.
*
*   A pair takes no allocator, but its members may. The arguments for one are
* those of its piecewise constructor: a tuple for each member, and so on if a
* member is a pair again.
*
*   std has it from C++20, and re_std from C++11. What stands for a pair, a
* tuple of two, an array of two or a complex number, is taken for one at every
* level, which std does from C++23; the members of a pair that is not const, and
* yet not given away, are passed on as they are from C++23, as pair's
* constructor does.
*
* HOW TO USE
* ----------
*   Include this header for re_std::uses_allocator_construction_args, part of
* re_std's <memory>.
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
* path:      /include/re_std/cpp/memory/uses_allocator_construction_args.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  AN OBJECT
    ---------
2.  A PAIR
    ------
3.  USES_ALLOCATOR_CONSTRUCTION_ARGS
    --------------------------------
*/

#ifndef RE_STD_MEMORY_USES_ALLOCATOR_CONSTRUCTION_ARGS_HPP
#define RE_STD_MEMORY_USES_ALLOCATOR_CONSTRUCTION_ARGS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // re_std
    #include "../tuple/make_from_tuple.hpp"          // make_from_tuple
    #include "../tuple/pair_piecewise.hpp"           // the constructor
    #include "../tuple/tuple.hpp"                    // tuple
    #include "../tuple/tuple_get.hpp"                // tuple_pieces, by get
    #include "../tuple/tuple_storage.hpp"            // tuple_way_of
    #include "../type_traits/enable_if.hpp"          // enable_if
    #include "../type_traits/remove_cv.hpp"          // remove_cv
    #include "../type_traits/remove_cvref.hpp"       // remove_cvref
    #include "../type_traits/remove_reference.hpp"   // remove_reference
    #include "../type_traits/void_t.hpp"             // void_t
    #include "../utility/declval.hpp"                // declval
    #include "../utility/forward.hpp"                // forward
    #include "../utility/integer_sequence.hpp"       // index_sequence
    #include "../utility/make_integer_sequence.hpp"  // make_index_sequence
    #include "../utility/move.hpp"                   // move
    #include "../utility/pair.hpp"                   // pair
    #include "../utility/pair_param.hpp"             // pair_like
    #include "../utility/piecewise_construct.hpp"    // piecewise_construct
    #include "./allocator_arg.hpp"                   // allocator_arg

    // std
    #include <cstddef>  // size_t


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  AN OBJECT
//==============================================================================

    // uses_args_way
    //   struct: the tuple for an object that takes an allocator in one Way. The
    // Args are references.
    template<typename    Way,
             typename    Allocator,
             typename... Args>
    struct uses_args_way;

    template<typename    Allocator,
             typename... Args>
    struct uses_args_way<tuple_way<0>, Allocator, Args...>
    {
        // type
        //   type: the tuple: the arguments alone.
        typedef tuple<Args...> type;

        /**
         * @brief Makes it.
         *
         * @param[in] _args  the arguments, passed on as they are.
         * @return it.
         */
        static RE_STD_CONSTEXPR
        type
        make(
            const Allocator&,
            Args... _args
        ) RE_STD_NOEXCEPT
        {
            return type(re_std::forward<Args>(_args)...);
        }
    };

    template<typename    Allocator,
             typename... Args>
    struct uses_args_way<tuple_way<1>, Allocator, Args...>
    {
        // type
        //   type: the tuple: the tag, the allocator and the arguments.
        typedef tuple<allocator_arg_t, const Allocator&, Args...> type;

        /**
         * @brief Makes it.
         *
         * @param[in] _allocator  the allocator.
         * @param[in] _args       the arguments, passed on as they are.
         * @return it.
         */
        static RE_STD_CONSTEXPR
        type
        make(
            const Allocator& _allocator,
            Args...          _args
        ) RE_STD_NOEXCEPT
        {
            return type(allocator_arg_t(),
                        _allocator,
                        re_std::forward<Args>(_args)...);
        }
    };

    template<typename    Allocator,
             typename... Args>
    struct uses_args_way<tuple_way<2>, Allocator, Args...>
    {
        // type
        //   type: the tuple: the arguments and the allocator.
        typedef tuple<Args..., const Allocator&> type;

        /**
         * @brief Makes it.
         *
         * @param[in] _allocator  the allocator.
         * @param[in] _args       the arguments, passed on as they are.
         * @return it.
         */
        static RE_STD_CONSTEXPR
        type
        make(
            const Allocator& _allocator,
            Args...          _args
        ) RE_STD_NOEXCEPT
        {
            return type(re_std::forward<Args>(_args)...,
                        _allocator);
        }
    };

    // uses_args
    //   trait: the arguments for a Type that is made of Args, which are
    // references.
    template<typename    Type,
             typename    Allocator,
             typename... Args>
    struct uses_args
        : uses_args_way<
              typename tuple_way_of<Type, Allocator, Args...>::type,
              Allocator,
              Args...>
    {};


//==============================================================================
// 2.  A PAIR
//==============================================================================

    // uses_args_of
    //   trait: the arguments for a Type that is made of the elements of a
    // Tuple, which is a reference.
    template<typename Type,
             typename Allocator,
             typename Tuple,
             typename Indices = make_index_sequence<
                 tuple_pieces<typename remove_cvref<Tuple>::type>::size> >
    struct uses_args_of;

    template<typename       Type,
             typename       Allocator,
             typename       Tuple,
             std::size_t... At>
    struct uses_args_of<Type, Allocator, Tuple, index_sequence<At...> >
    {
        // pieces, args
        //   type: how the elements are found, and what makes the arguments.
        typedef tuple_pieces<typename remove_cvref<Tuple>::type> pieces;

        typedef uses_args<Type,
                          Allocator,
                          decltype(pieces::template part<At>(
                              re_std::declval<Tuple>()))...>     args;

        // type
        //   type: the arguments.
        typedef typename args::type type;

        /**
         * @brief Makes them.
         *
         * @param[in] _allocator  the allocator.
         * @param[in] _tuple      the tuple, passed on as it is.
         * @return them.
         */
        static RE_STD_CONSTEXPR
        type
        make(
            const Allocator& _allocator,
            Tuple            _tuple
        ) RE_STD_NOEXCEPT
        {
            return (static_cast<void>(_tuple),
                    args::make(_allocator,
                               pieces::template part<At>(
                                   re_std::forward<Tuple>(_tuple))...));
        }
    };

    // uses_args<pair<T1, T2>, Allocator, Args...>
    //   trait: there are no arguments for a pair in general.
    template<typename    T1,
             typename    T2,
             typename    Allocator,
             typename... Args>
    struct uses_args<pair<T1, T2>, Allocator, Args...>
    {};

    // uses_args<pair<T1, T2>, Allocator, Tag, Tuple1, Tuple2>
    //   trait: those of two tuples of arguments, one for each member.
    template<typename T1,
             typename T2,
             typename Allocator,
             typename Tag,
             typename Tuple1,
             typename Tuple2>
    struct uses_args<pair<T1, T2>, Allocator, Tag, Tuple1, Tuple2>
    {
        // type
        //   type: the tag and the two.
        typedef tuple<piecewise_construct_t,
                      typename uses_args_of<T1, Allocator, Tuple1>::type,
                      typename uses_args_of<T2, Allocator, Tuple2>::type> type;

        /**
         * @brief Makes them.
         *
         * @param[in] _allocator  the allocator.
         * @param[in] _x          the arguments for the first member.
         * @param[in] _y          the arguments for the second member.
         * @return them.
         */
        static RE_STD_CONSTEXPR
        type
        make(
            const Allocator& _allocator,
            Tag,
            Tuple1           _x,
            Tuple2           _y
        ) RE_STD_NOEXCEPT
        {
            return type(piecewise_construct_t(),
                        uses_args_of<T1, Allocator, Tuple1>::make(
                            _allocator,
                            re_std::forward<Tuple1>(_x)),
                        uses_args_of<T2, Allocator, Tuple2>::make(
                            _allocator,
                            re_std::forward<Tuple2>(_y)));
        }
    };

    // uses_args<pair<T1, T2>, Allocator>
    //   trait: those of nothing.
    template<typename T1,
             typename T2,
             typename Allocator>
    struct uses_args<pair<T1, T2>, Allocator>
    {
        // type
        //   type: the tag and the two.
        typedef tuple<piecewise_construct_t,
                      typename uses_args<T1, Allocator>::type,
                      typename uses_args<T2, Allocator>::type> type;

        /**
         * @brief Makes them.
         *
         * @param[in] _allocator  the allocator.
         * @return them.
         */
        static RE_STD_CONSTEXPR
        type
        make(
            const Allocator& _allocator
        ) RE_STD_NOEXCEPT
        {
            return type(piecewise_construct_t(),
                        uses_args<T1, Allocator>::make(_allocator),
                        uses_args<T2, Allocator>::make(_allocator));
        }
    };

    // uses_args<pair<T1, T2>, Allocator, U1, U2>
    //   trait: those of one argument for each member.
    template<typename T1,
             typename T2,
             typename Allocator,
             typename U1,
             typename U2>
    struct uses_args<pair<T1, T2>, Allocator, U1, U2>
    {
        // type
        //   type: the tag and the two.
        typedef tuple<piecewise_construct_t,
                      typename uses_args<T1, Allocator, U1>::type,
                      typename uses_args<T2, Allocator, U2>::type> type;

        /**
         * @brief Makes them.
         *
         * @param[in] _allocator  the allocator.
         * @param[in] _u          the argument for the first member.
         * @param[in] _v          the argument for the second member.
         * @return them.
         */
        static RE_STD_CONSTEXPR
        type
        make(
            const Allocator& _allocator,
            U1               _u,
            U2               _v
        ) RE_STD_NOEXCEPT
        {
            return type(piecewise_construct_t(),
                        uses_args<T1, Allocator, U1>::make(
                            _allocator,
                            re_std::forward<U1>(_u)),
                        uses_args<T2, Allocator, U2>::make(
                            _allocator,
                            re_std::forward<U2>(_v)));
        }
    };

    // uses_args_base
    //   function: declared only: finds the pair that an object is, or is
    // derived from, given as the object is.
    template<typename U1,
             typename U2>
    pair<U1, U2>&&
    uses_args_base(
        pair<U1, U2>&&
    );

    template<typename U1,
             typename U2>
    const pair<U1, U2>&
    uses_args_base(
        const pair<U1, U2>&
    );

#if RE_STD_LANG_IS_CPP23_OR_HIGHER

    template<typename U1,
             typename U2>
    pair<U1, U2>&
    uses_args_base(
        pair<U1, U2>&
    );

    template<typename U1,
             typename U2>
    const pair<U1, U2>&&
    uses_args_base(
        const pair<U1, U2>&&
    );

#endif  // RE_STD_LANG_IS_CPP23_OR_HIGHER

    // uses_args_maker
    //   class: stands for a Pair that an Allocator is to give memory to, and
    // that a Source, a reference, can be turned into: it is when the pair is
    // made.
    template<typename Pair,
             typename Allocator,
             typename Source>
    class uses_args_maker
    {
    public:
        /**
         * @brief Notes what the pair is to be made of.
         *
         * @param[in] _allocator  the allocator.
         * @param[in] _source     the thing.
         */
        RE_STD_CONSTEXPR
        uses_args_maker(
            const Allocator& _allocator,
            Source           _source
        ) RE_STD_NOEXCEPT
            : m_allocator(_allocator),
              m_source(re_std::forward<Source>(_source))
        {}

        /**
         * @brief Makes the pair.
         *
         * @return it.
         */
        RE_STD_CONSTEXPR
        operator Pair() const
        {
            return m_make(re_std::forward<Source>(m_source));
        }

    private:
        /**
         * @brief Makes the pair again, its members with the allocator, of one
         *        that the source was turned into.
         *
         * @param[in] _pair  that one, or the source where it is one.
         * @return the pair.
         */
        RE_STD_CONSTEXPR
        Pair
        m_make(
            const Pair& _pair
        ) const
        {
            return re_std::make_from_tuple<Pair>(
                uses_args<Pair, Allocator, const Pair&>::make(m_allocator,
                                                              _pair));
        }

        /**
         * @brief Makes the pair of one that may be moved from.
         *
         * @param[in,out] _pair  that one.
         * @return the pair.
         */
        RE_STD_CONSTEXPR
        Pair
        m_make(
            Pair&& _pair
        ) const
        {
            return re_std::make_from_tuple<Pair>(
                uses_args<Pair, Allocator, Pair&&>::make(
                    m_allocator,
                    re_std::move(_pair)));
        }

        // m_allocator, m_source
        //   member: the allocator, and what the pair is to be made of.
        const Allocator& m_allocator;
        Source           m_source;
    };

    // uses_args_one
    //   trait: the arguments for a pair that is made of one thing: here of one
    // that is no pair, and does not stand for one.
    template<typename T1,
             typename T2,
             typename Allocator,
             typename Source,
             typename = void>
    struct uses_args_one
    {
        // type
        //   type: what will turn into the pair.
        typedef tuple<uses_args_maker<pair<T1, T2>, Allocator, Source> > type;

        /**
         * @brief Makes them.
         *
         * @param[in] _allocator  the allocator.
         * @param[in] _source     the thing.
         * @return them.
         */
        static RE_STD_CONSTEXPR
        type
        make(
            const Allocator& _allocator,
            Source           _source
        ) RE_STD_NOEXCEPT
        {
            return type(uses_args_maker<pair<T1, T2>, Allocator, Source>(
                _allocator,
                re_std::forward<Source>(_source)));
        }
    };

    // uses_args_one<T1, T2, Allocator, Source, a pair>
    //   trait: of a pair, or of what is derived from one.
    template<typename T1,
             typename T2,
             typename Allocator,
             typename Source>
    struct uses_args_one
    <
        T1,
        T2,
        Allocator,
        Source,
        void_t<decltype(internal::uses_args_base(re_std::declval<Source>()))>
    >
    {
        // given, first_given, second_given, args
        //   type: the pair as it is given, its members as they are with it, and
        // what makes the arguments.
        typedef decltype(internal::uses_args_base(
            re_std::declval<Source>())) given;

        typedef typename given_with<
            given,
            typename remove_reference<given>::type::first_type>::type
            first_given;
        typedef typename given_with<
            given,
            typename remove_reference<given>::type::second_type>::type
            second_given;

        typedef uses_args<pair<T1, T2>, Allocator, first_given, second_given>
            args;

        // type
        //   type: the arguments.
        typedef typename args::type type;

        /**
         * @brief Makes them.
         *
         * @param[in] _allocator  the allocator.
         * @param[in] _source     the pair.
         * @return them.
         */
        static RE_STD_CONSTEXPR
        type
        make(
            const Allocator& _allocator,
            given            _source
        ) RE_STD_NOEXCEPT
        {
            return args::make(_allocator,
                              static_cast<first_given>(_source.first),
                              static_cast<second_given>(_source.second));
        }
    };

    // uses_args_one<T1, T2, Allocator, Source, what stands for a pair>
    //   trait: of a tuple of two, an array of two or a complex number.
    template<typename T1,
             typename T2,
             typename Allocator,
             typename Source>
    struct uses_args_one
    <
        T1,
        T2,
        Allocator,
        Source,
        typename enable_if<
            pair_like<typename remove_cvref<Source>::type>::value>::type
    >
    {
        // parts, args
        //   type: how the parts are found, and what makes the arguments.
        typedef pair_like<typename remove_cvref<Source>::type> parts;

        typedef uses_args<pair<T1, T2>,
                          Allocator,
                          decltype(parts::template part<0>(
                              re_std::declval<Source>())),
                          decltype(parts::template part<1>(
                              re_std::declval<Source>()))> args;

        // type
        //   type: the arguments.
        typedef typename args::type type;

        /**
         * @brief Makes them.
         *
         * @param[in] _allocator  the allocator.
         * @param[in] _source     what stands for a pair.
         * @return them.
         */
        static RE_STD_CONSTEXPR
        type
        make(
            const Allocator& _allocator,
            Source           _source
        ) RE_STD_NOEXCEPT
        {
            return args::make(
                _allocator,
                parts::template part<0>(re_std::forward<Source>(_source)),
                parts::template part<1>(re_std::forward<Source>(_source)));
        }
    };

    // uses_args<pair<T1, T2>, Allocator, Source>
    //   trait: those of one thing.
    template<typename T1,
             typename T2,
             typename Allocator,
             typename Source>
    struct uses_args<pair<T1, T2>, Allocator, Source>
        : uses_args_one<T1, T2, Allocator, Source>
    {};

}  // internal


//==============================================================================
// 3.  USES_ALLOCATOR_CONSTRUCTION_ARGS
//==============================================================================

/**
 * @brief Finds the arguments for a Type that is made of _args and is to take
 *        its memory from an allocator, if it takes one (C++20).
 *
 * @param[in] _allocator  the allocator.
 * @param[in] _args       the arguments, forwarded.
 * @return a tuple of references to them, with the allocator among them; for a
 *         pair, piecewise_construct and two such tuples.
 */
template<typename    Type,
         typename    Allocator,
         typename... Args>
RE_STD_CONSTEXPR
typename internal::uses_args<
    typename remove_cv<Type>::type,
    Allocator,
    Args&&...>::type
uses_allocator_construction_args(
    const Allocator& _allocator,
    Args&&...        _args
) RE_STD_NOEXCEPT
{
    return internal::uses_args<
        typename remove_cv<Type>::type,
        Allocator,
        Args&&...>::make(_allocator,
                         re_std::forward<Args>(_args)...);
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_MEMORY_USES_ALLOCATOR_CONSTRUCTION_ARGS_HPP
