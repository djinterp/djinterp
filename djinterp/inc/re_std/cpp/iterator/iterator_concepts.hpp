/*******************************************************************************
* djinterp [re_std]                                        iterator_concepts.hpp
*
* the concepts of iterators:
*   indirectly_readable, indirectly_writable, weakly_incrementable,
* incrementable, input_or_output_iterator, sentinel_for, sized_sentinel_for,
* input_iterator, output_iterator, forward_iterator, bidirectional_iterator,
* random_access_iterator and contiguous_iterator, as the standard states them.
*
*   What an iterator calls itself is read by re_std's own rule
* (iter_concept.hpp), so that one of std's, of re_std's, or of a program's that
* names either library's tags, is judged alike.
*
*   Below C++20, which has no concepts, iterator_checks.hpp asks the same of an
* iterator for re_std's own algorithms.
*
* HOW TO USE
* ----------
*   Include this header for re_std::input_iterator and the others, part of
* re_std's <iterator>; it needs C++20 or later:
*
*     template<re_std::random_access_iterator Iter> void shuffle_all(Iter _it);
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
* requires:  C++20 <--> C++26
* path:      /inc/re_std/cpp/iterator/iterator_concepts.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_ITERATOR_CONCEPTS_HPP
#define RE_STD_ITERATOR_CONCEPTS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// std
#include <cstddef>  // ptrdiff_t
// re_std
#include "../concepts/common_reference_with.hpp"  // common_reference_with
#include "../concepts/derived_from.hpp"           // derived_from
#include "../concepts/equality_comparable.hpp"    // the exposition-only one
#include "../concepts/movable.hpp"                // movable
#include "../concepts/regular.hpp"                // regular
#include "../concepts/same_as.hpp"                // same_as
#include "../concepts/semiregular.hpp"            // semiregular
#include "../concepts/totally_ordered.hpp"        // totally_ordered
#include "../memory/to_address.hpp"               // to_address
#include "../type_traits/type_traits.hpp"         // add_pointer, is_...,
                                                  // remove_cv, remove_cvref
#include "./contiguous_iterator_tag.hpp"  // contiguous_iterator_tag
#include "./iter_concept.hpp"             // iterator_kind
#include "./iter_difference_t.hpp"        // iter_difference_t
#include "./iter_move.hpp"                // iter_rvalue_reference_t
#include "./iter_reference_t.hpp"         // iter_reference_t
#include "./iter_value_t.hpp"             // iter_value_t
#include "./iterator_traits_found.hpp"    // referable


namespace re_std
{

namespace internal
{

    // dereferenced_as
    //   concept: what indirectly_readable asks of a type without its reference
    // and const.
    template<typename In>
    concept dereferenced_as
        =  requires(const In _in)
           {
               typename iter_value_t<In>;
               typename iter_reference_t<In>;
               typename iter_rvalue_reference_t<In>;
               { *_in } -> same_as<iter_reference_t<In> >;
               { ranges::iter_move(_in) } ->
                   same_as<iter_rvalue_reference_t<In> >;
           }
        && common_reference_with<iter_reference_t<In>&&, iter_value_t<In>&>
        && common_reference_with<iter_reference_t<In>&&,
                                 iter_rvalue_reference_t<In>&&>
        && common_reference_with<iter_rvalue_reference_t<In>&&,
                                 const iter_value_t<In>&>;

#if defined(__SIZEOF_INT128__)
    // widest_difference
    //   type: the compiler's own integer of 128 bits, which a strict C++ mode
    // takes for no integer.
    __extension__ typedef __int128 widest_difference;
#else
    // widest_difference
    //   type: ptrdiff_t, as the compiler has no integer of its own.
    typedef std::ptrdiff_t widest_difference;
#endif

    // signed_integer_like
    //   concept: a type to count steps by, back and forth: a signed integer, of
    // the compiler's own ones too.
    template<typename Type>
    concept signed_integer_like
        =  (    is_integral<Type>::value
             && is_signed<Type>::value )
        || is_same<typename remove_cv<Type>::type, widest_difference>::value;

}  // internal

// indirectly_readable
//   concept: what can be read through by *: an iterator, a pointer, or a
// smart pointer.
template<typename In>
concept indirectly_readable
    = internal::dereferenced_as<typename remove_cvref<In>::type>;

// indirectly_writable
//   concept: what a value of Type can be written through by *.
template<typename Out,
         typename Type>
concept indirectly_writable
    = requires(Out&&  _out,
               Type&& _value)
      {
          *_out = static_cast<Type&&>(_value);
          *static_cast<Out&&>(_out) = static_cast<Type&&>(_value);
          const_cast<const iter_reference_t<Out>&&>(*_out) =
              static_cast<Type&&>(_value);
          const_cast<const iter_reference_t<Out>&&>(
              *static_cast<Out&&>(_out)) = static_cast<Type&&>(_value);
      };

// weakly_incrementable
//   concept: what can be stepped by ++, and knows a type for the distance.
template<typename Iter>
concept weakly_incrementable
    =  movable<Iter>
    && requires(Iter _it)
       {
           typename iter_difference_t<Iter>;
           requires internal::signed_integer_like<iter_difference_t<Iter> >;
           { ++_it } -> same_as<Iter&>;
           _it++;
       };

// incrementable
//   concept: one whose steps can be repeated from a copy.
template<typename Iter>
concept incrementable
    =  regular<Iter>
    && weakly_incrementable<Iter>
    && requires(Iter _it)
       {
           { _it++ } -> same_as<Iter>;
       };

// input_or_output_iterator
//   concept: any iterator at all.
template<typename Iter>
concept input_or_output_iterator
    =  requires(Iter _it)
       {
           { *_it } -> internal::referable;
       }
    && weakly_incrementable<Iter>;

// sentinel_for
//   concept: what marks the end for an iterator.
template<typename Sent,
         typename Iter>
concept sentinel_for
    =  semiregular<Sent>
    && input_or_output_iterator<Iter>
    && internal::weakly_equality_comparable_with<Sent, Iter>;

// disable_sized_sentinel_for
//   constant: true, by a specialization of a program's, for a sentinel that can
// be subtracted from an iterator and does not mean the distance.
template<typename Sent,
         typename Iter>
inline constexpr bool disable_sized_sentinel_for = false;

// sized_sentinel_for
//   concept: a sentinel whose distance is known at once.
template<typename Sent,
         typename Iter>
concept sized_sentinel_for
    =  sentinel_for<Sent, Iter>
    && (!disable_sized_sentinel_for<typename remove_cv<Sent>::type,
                                    typename remove_cv<Iter>::type>)
    && requires(const Iter& _it,
                const Sent& _sent)
       {
           { _sent - _it } -> same_as<iter_difference_t<Iter> >;
           { _it - _sent } -> same_as<iter_difference_t<Iter> >;
       };

// input_iterator
//   concept: an iterator that is read through, once at least.
template<typename Iter>
concept input_iterator
    =  input_or_output_iterator<Iter>
    && indirectly_readable<Iter>
    && derived_from<typename internal::iterator_kind<Iter>::type,
                    input_iterator_tag>;

// output_iterator
//   concept: one that a Type is written through.
template<typename Iter,
         typename Type>
concept output_iterator
    =  input_or_output_iterator<Iter>
    && indirectly_writable<Iter, Type>
    && requires(Iter   _it,
                Type&& _value)
       {
           *_it++ = static_cast<Type&&>(_value);
       };

// forward_iterator
//   concept: one that may go the same way again.
template<typename Iter>
concept forward_iterator
    =  input_iterator<Iter>
    && derived_from<typename internal::iterator_kind<Iter>::type,
                    forward_iterator_tag>
    && incrementable<Iter>
    && sentinel_for<Iter, Iter>;

// bidirectional_iterator
//   concept: one that goes back as well.
template<typename Iter>
concept bidirectional_iterator
    =  forward_iterator<Iter>
    && derived_from<typename internal::iterator_kind<Iter>::type,
                    bidirectional_iterator_tag>
    && requires(Iter _it)
       {
           { --_it } -> same_as<Iter&>;
           { _it-- } -> same_as<Iter>;
       };

// random_access_iterator
//   concept: one that goes any distance in a step.
template<typename Iter>
concept random_access_iterator
    =  bidirectional_iterator<Iter>
    && derived_from<typename internal::iterator_kind<Iter>::type,
                    random_access_iterator_tag>
    && totally_ordered<Iter>
    && sized_sentinel_for<Iter, Iter>
    && requires(Iter                          _it,
                const Iter                    _from,
                const iter_difference_t<Iter> _n)
       {
           { _it += _n } -> same_as<Iter&>;
           { _from + _n } -> same_as<Iter>;
           { _n + _from } -> same_as<Iter>;
           { _it -= _n } -> same_as<Iter&>;
           { _from - _n } -> same_as<Iter>;
           { _from[_n] } -> same_as<iter_reference_t<Iter> >;
       };

// contiguous_iterator
//   concept: one whose elements lie side by side.
template<typename Iter>
concept contiguous_iterator
    =  random_access_iterator<Iter>
    && derived_from<typename internal::iterator_kind<Iter>::type,
                    contiguous_iterator_tag>
    && is_lvalue_reference<iter_reference_t<Iter> >::value
    && same_as<iter_value_t<Iter>,
               typename remove_cvref<iter_reference_t<Iter> >::type>
    && requires(const Iter& _it)
       {
           { re_std::to_address(_it) } ->
               same_as<typename add_pointer<iter_reference_t<Iter> >::type>;
       };

}  // re_std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_ITERATOR_CONCEPTS_HPP
