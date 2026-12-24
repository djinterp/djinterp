/*******************************************************************************
* djinterp [meta]                                                     lookup.hpp
*
* The C++ face of lookup.h: find a record by a key it declares.
*   It finds a record by a key whose position the record declares, as a typed
* compile-time scan or through a `dj_lookup_view`.
*   What C++ adds, and why it is not just a wrapper. lookup.h has to compare
* keys through a widened carrier, because a runtime descriptor cannot name a
* type. That is why it has four find entry points - unsigned, signed, string,
* bytes - and why a key that is none of those has nowhere to go.
*   The compile-time form has no such limit. `DTypedView` compares keys with
* `operator<` and `operator==` on the member's own type, so a std::string key, a
* user comparator, a DFixedString, or anything else with an ordering works
* without a fifth entry point and without a widening step. The C form remains
* for the case it is for: bytes whose record type is not visible where the
* search happens.
*   Both produce the same answer shape. `DLookupResult` is the C struct's
* contract - found, index, and on a miss the insertion point rather than a
* sentinel - so a caller written against one reads the same from the other.
*   The comparator is a type, not a flag. D_LOOKUP_FLAG_CASE_INSENSITIVE exists
* in C because a comparator cannot be passed at zero cost through a struct. Here
* it is a template parameter with a default, so `ascii_fold_less` is one
* comparator among any number and the framework's own is not privileged.
* `DCiLess` is provided because the ASCII fold is the one comparison the C side
* had to get right for determinacy - std::tolower is locale-dependent, so a
* registry keyed on it answers differently under different locales, and that
* reasoning is unchanged here.
*   Sortedness is still a claim. `sorted_tag` and `unsorted_tag` pick the scan
* at compile time by overload rather than by branch, so the bisection and the
* walk are separate functions and neither pays for the other. What they do not
* do is verify the claim: asserting a view is ordered costs the scan the
* bisection was avoiding. A wrong tag misses keys that are present, exactly as a
* wrong flag does in C.
*
* HOW TO USE
* ----------
*   Include it and view records through a DTypedView over a field, then
* find(key, sorted_tag()) or find(key, unsorted_tag()) for a DLookupResult;
* lower_view gives the C dj_lookup_view where the record type is not visible.
* DCiLess compares ASCII-folded.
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
* path:      /inc/djinterp/cpp/meta/lookup.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.05
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TRAITS
    ------
2.  ORDERING TAGS AND COMPARATORS
    -----------------------------
3.  THE RESULT
    ----------
4.  THE COMPILE-TIME VIEW
    ---------------------
5.  THE RUNTIME VIEW
    ----------------
6.  LOWERING
    --------
7.  LAYOUT ASSERTIONS
    -----------------
*/

#ifndef DJINTERP_META_LOOKUP_HPP
#define DJINTERP_META_LOOKUP_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t, NULL
#include <type_traits>  // std::enable_if, std::false_type, std::is_same
#include <utility>      // std::declval
// djinterp
#include "../djinterp.hpp"        // framework root
#include "../../c/meta/lookup.h"  // D_LOOKUP_FLAG_*, dj_lookup_view
#if (RE_STD_HAS_INT64) && (D_ENV_LANG_USING_CPP)
    #include "./type_info_cpp.hpp"  // D_TYPE_*: type_info.h's C++ bits
#endif
#include "./kv.hpp"  // is_kv_addressable, is_kv_scalar, kv_void_t
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t,
                                                    // uint16_t, uint32_t,
                                                    // uint64_t


NS_DJINTERP


//==============================================================================
// 1.  TRAITS
//==============================================================================

NS_INTERNAL

    // lookup_less_t
    //   type: the result of `a < b`, if the expression is well-formed. An
    // alias template so the failure lands in the immediate context; see the
    // note in kv.hpp on why a member typedef would not.
    template<typename Type>
    using lookup_less_t = decltype(std::declval<const Type&>() <
                                   std::declval<const Type&>());

    // lookup_equal_t
    //   type: the result of `a == b`, under the same rule.
    template<typename Type>
    using lookup_equal_t = decltype(std::declval<const Type&>() ==
                                    std::declval<const Type&>());

NS_END  // internal

// is_ordered
//   trait: whether `Type` has both an ordering and an equality (failure
// case). This is the whole requirement a key must meet, stated once.
template<typename Type,
         typename Enable = void>
struct is_ordered : std::false_type
{};

// is_ordered
//   trait: partial specialization for a type supporting `<` and `==`.
template<typename Type>
struct is_ordered<Type,
                  kv_void_t<internal::lookup_less_t<Type>,
                            internal::lookup_equal_t<Type>>>
    : std::true_type
{};

// is_lookup_key
//   trait: whether `Type` may serve as a key. Ordering is the requirement;
// being a scalar is not, which is the difference from the C side.
template<typename Type>
struct is_lookup_key
{
    static D_CONSTEXPR bool value = is_ordered<Type>::value;
};

// is_lowerable_key
//   trait: whether a key of this type can also be searched for through the C
// entry points - an integral or enumeration type the widened carrier can
// hold. A key that is ordered but not this is C++-only, and `lower_view` is
// gated on it rather than silently reinterpreting the bytes.
template<typename Type>
struct is_lowerable_key
{
    static D_CONSTEXPR bool value = is_kv_scalar<Type>::value;
};


//==============================================================================
// 2.  ORDERING TAGS AND COMPARATORS
//==============================================================================

// sorted_tag
//   type: asserts the records are in ascending key order, selecting the
// bisecting scan. A CLAIM, not a check - verifying it costs the scan the
// bisection exists to avoid.
struct sorted_tag
{};

// unsorted_tag
//   type: makes no ordering claim, selecting the linear scan.
struct unsorted_tag
{};

// DNaturalLess
//   struct: the default comparator - `operator<` on the key's own type.
template<typename Key>
struct DNaturalLess
{
    D_CONSTEXPR
    bool operator()(
        const Key& _lhs,
        const Key& _rhs
    ) const D_NOEXCEPT
    {
        return (_lhs < _rhs);
    }
};

// DCiLess
//   struct: case-insensitive ordering over NUL-terminated strings, folding
// ASCII only.
//   THE FOLD IS LOCALE-FREE AND DELIBERATELY ASCII-ONLY, for the reason
// lookup.h gives: std::tolower answers differently under different locales, so
// a registry keyed on it is not deterministic across builds. It defers to the
// C fold so there is one table and not two.
struct DCiLess
{
    bool operator()(
        const char* _lhs,
        const char* _rhs
    ) const D_NOEXCEPT
    {
        return (::d_lookup_compare_string(_lhs, _rhs, true) < 0);
    }
};


//==============================================================================
// 3.  THE RESULT
//==============================================================================

// DLookupResult
//   struct: the outcome of a search. On a miss `index` is the INSERTION POINT
// rather than a sentinel, so a caller that failed to find a key already knows
// where to put it - the same contract dj_lookup_result carries.
template<typename Record>
struct DLookupResult
{
    const Record* m_record;  // borrowed; null when not found
    std::size_t    m_index;   // position when found; insertion point when not
    bool           m_found;   // the verdict

    // operator bool
    //   function: the verdict, so a result may be tested directly.
    explicit D_CONSTEXPR
    operator bool() const D_NOEXCEPT
    {
        return m_found;
    }
};


//==============================================================================
// 4.  THE COMPILE-TIME VIEW
//==============================================================================

// DTypedView
//   class: a contiguous array of records and the field their key sits in,
// both known at compile time. The key is compared with its OWN TYPE, so no
// widening happens and any ordered type serves.
template<typename Field,
         typename Compare =
             DNaturalLess<typename Field::member_type>>
class DTypedView
{
public:
    using record_type = typename Field::record_type;
    using key_type    = typename Field::member_type;
    using field_type  = Field;
    using compare_type = Compare;
    using result_type = DLookupResult<record_type>;

    static_assert(is_lookup_key<key_type>::value,
                  "lookup: a key type must support both `<` and `==`.");

    DTypedView(
        const record_type* _records,
        std::size_t        _count
    ) D_NOEXCEPT
        : m_records(_records),
          m_count(_count),
          m_compare(Compare())
    {}

    DTypedView(
        const record_type* _records,
        std::size_t        _count,
        const Compare&    _compare
    ) D_NOEXCEPT
        : m_records(_records),
          m_count(_count),
          m_compare(_compare)
    {}

    const record_type* data() const D_NOEXCEPT
    {
        return m_records;
    }

    std::size_t size() const D_NOEXCEPT
    {
        return m_count;
    }

    bool empty() const D_NOEXCEPT
    {
        return ( (!m_records) ||
                 (m_count == 0u) );
    }

    // at
    //   function: the record at an index, or null past the end.
    const record_type* at(
        std::size_t _index
    ) const D_NOEXCEPT
    {
        // an index past the end names no record
        if ( (empty()) ||
             (_index >= m_count) )
        {
            return NULL;
        }

        return (m_records + _index);
    }

    // key_at
    //   function: the key of the record at an index, by its own type.
    const key_type& key_at(
        std::size_t _index
    ) const D_NOEXCEPT
    {
        return Field::get(m_records[_index]);
    }

    // find
    //   function: the linear scan, selected by tag rather than by branch, so
    // the two scans are separate functions and neither pays for the other.
    result_type find(
        const key_type& _key,
        unsorted_tag
    ) const D_NOEXCEPT
    {
        result_type result = { NULL, 0u, false };
        std::size_t index;

        // an empty view misses at insertion point zero
        if (empty())
        {
            return result;
        }

        // walk every record; an unordered view appends on a miss
        for (index = 0u; index < m_count; ++index)
        {
            if ( (!m_compare(key_at(index), _key)) &&
                 (!m_compare(_key, key_at(index))) )
            {
                result.m_record = (m_records + index);
                result.m_index  = index;
                result.m_found  = true;

                return result;
            }
        }

        result.m_index = m_count;

        return result;
    }

    // find
    //   function: the bisecting scan, narrowing to the insertion point when
    // the key is absent.
    //   THE MIDPOINT IS low + (high - low) / 2, for the reason lookup.h gives:
    // the obvious form overflows and nothing would report it.
    result_type find(
        const key_type& _key,
        sorted_tag
    ) const D_NOEXCEPT
    {
        result_type result = { NULL, 0u, false };
        std::size_t low;
        std::size_t high;
        std::size_t mid;

        // an empty view misses at insertion point zero
        if (empty())
        {
            return result;
        }

        low  = 0u;
        high = m_count;

        // bisect, narrowing to the insertion point when the key is absent
        while (low < high)
        {
            mid = low + ((high - low) / 2u);

            // the record sorts before the key, so the key is to the right
            if (m_compare(key_at(mid), _key))
            {
                low = mid + 1u;
            }
            else if (m_compare(_key, key_at(mid)))
            {
                high = mid;
            }
            else
            {
                result.m_record = (m_records + mid);
                result.m_index  = mid;
                result.m_found  = true;

                return result;
            }
        }

        result.m_index = low;

        return result;
    }

    // find
    //   function: the unsorted scan, for a caller that names no tag. THE SAFE
    // DEFAULT: a wrong sortedness claim misses keys that are present, and the
    // linear scan is never wrong, only slower.
    result_type find(
        const key_type& _key
    ) const D_NOEXCEPT
    {
        return find(_key, unsorted_tag());
    }

    // contains
    //   function: the verdict, for a caller that wants no record.
    bool contains(
        const key_type& _key
    ) const D_NOEXCEPT
    {
        return find(_key).m_found;
    }

    const record_type* begin() const D_NOEXCEPT
    {
        return m_records;
    }

    const record_type* end() const D_NOEXCEPT
    {
        return (m_records + m_count);
    }

private:
    const record_type* m_records;
    std::size_t        m_count;
    Compare           m_compare;
};

// make_typed_view
//   function: deduce a view from an array, so the record count is not written
// out and cannot disagree with the array.
template<typename    Field,
         typename    Record,
         std::size_t Count>
D_INLINE
DTypedView<Field>
make_typed_view(
    const Record (&_records)[Count]
) D_NOEXCEPT
{
    static_assert(std::is_same<Record,
                               typename Field::record_type>::value,
                  "lookup: the field's record type must match the array's.");

    return DTypedView<Field>(_records, Count);
}


//==============================================================================
// 5.  THE RUNTIME VIEW
//==============================================================================

// DLookupView
//   class: the runtime form. PRIVATELY INHERITS THE C STRUCT AND ADDS NO DATA
// MEMBER, so its layout is the C struct's and the address of one is the
// address of the other.
class DLookupView : private ::dj_lookup_view
{
public:
    DLookupView() D_NOEXCEPT
        : ::dj_lookup_view()
    {}

    DLookupView(
        const void*      _records,
        std::size_t      _stride,
        std::size_t      _count,
        re_std::uint32_t _key_offset,
        re_std::uint32_t _key_size,
        re_std::uint16_t _flags = D_LOOKUP_FLAG_NONE
    ) D_NOEXCEPT
    {
        static_cast< ::dj_lookup_view&>(*this) =
            ::d_lookup_view_make(_records,
                                 _stride,
                                 _count,
                                 _key_offset,
                                 _key_size,
                                 _flags);
    }

    bool empty() const D_NOEXCEPT
    {
        return ::d_lookup_view_is_empty(this);
    }

    std::size_t size() const D_NOEXCEPT
    {
        return ::dj_lookup_view::count;
    }

    const void* at(
        std::size_t _index
    ) const D_NOEXCEPT
    {
        return ::d_lookup_at(this, _index);
    }

    // find
    //   function: search by a scalar key, routed to the signed or unsigned C
    // entry point by the key's type rather than by the caller.
    template<typename Key>
    typename std::enable_if<is_lowerable_key<Key>::value,
                            DLookupResult<void>>::type find(
        Key _key
    ) const D_NOEXCEPT
    {
        ::dj_lookup_result   raw;
        DLookupResult<void> result;

        // a signed key must not be widened as though it were unsigned
        if (std::is_signed<Key>::value)
        {
            raw = ::d_lookup_find_signed(this,
                                         static_cast<re_std::int64_t>(_key));
        }
        else
        {
            raw = ::d_lookup_find_unsigned(this,
                                           static_cast<re_std::uint64_t>(_key));
        }

        result.m_record = raw.record;
        result.m_index  = raw.index;
        result.m_found  = raw.found;

        return result;
    }

    // find
    //   function: search by a string key, honouring the view's case flag.
    DLookupResult<void> find(
        const char* _key
    ) const D_NOEXCEPT
    {
        ::dj_lookup_result   raw;
        DLookupResult<void> result;

        raw = ::d_lookup_find_string(this, _key);

        result.m_record = raw.record;
        result.m_index  = raw.index;
        result.m_found  = raw.found;

        return result;
    }

    const ::dj_lookup_view& c_ref() const D_NOEXCEPT
    {
        return *this;
    }
};


//==============================================================================
// 6.  LOWERING
//==============================================================================

// lower_view
//   function: a compile-time view as a runtime one, for handing to C.
//   ENABLED ONLY WHEN THE KEY CAN CROSS. A key that is ordered but not scalar
// - a std::string, a DFixedString, a user type - has no widened form, and
// reinterpreting its bytes as an integer is the class of mistake this whole
// module exists to remove. The substitution failure says so at the call site.
template<typename View>
D_INLINE
typename std::enable_if<
    ( is_lowerable_key<typename View::key_type>::value &&
      View::field_type::has_offset ),
    DLookupView>::type
lower_view(
    const View&      _view,
    re_std::uint16_t _flags = D_LOOKUP_FLAG_NONE
) D_NOEXCEPT
{
    static_assert(is_kv_addressable<typename View::record_type>::value,
                  "lookup: a record whose view crosses to C must be "
                  "standard-layout and trivially copyable.");

    //   THE FIELD'S TWO CONSTANTS GO STRAIGHT ACROSS. There is no lowering
    // step any more, because there is nothing to lower into: `offset` and
    // `size` are the C arguments, and kv.hpp's gate on has_offset is what the
    // enable_if above already checks.
    //   THE SIGNED FLAG IS FOLDED IN HERE, from the field's member type rather
    // than from a descriptor bit. lookup.h moved it onto the view when the
    // descriptor went away, and this is the one place that knows the key's
    // actual C++ type - so it is the right place to decide.
    return DLookupView(
        _view.data(),
        sizeof(typename View::record_type),
        _view.size(),
        static_cast<re_std::uint32_t>(View::field_type::offset),
        static_cast<re_std::uint32_t>(View::field_type::size),
        static_cast<re_std::uint16_t>(
            _flags | (View::field_type::is_signed
                          ? D_LOOKUP_FLAG_KEY_SIGNED
                          : 0u)));
}


//==============================================================================
// 7.  LAYOUT ASSERTIONS
//==============================================================================

static_assert((sizeof(DLookupView) == sizeof(::dj_lookup_view)),
              "lookup_view must add no storage to dj_lookup_view.");
static_assert(std::is_standard_layout<DLookupView>::value,
              "lookup_view must be standard-layout for the base to sit at "
              "offset zero.");

//   THE RESULT SHAPES MUST AGREE. A caller reading `index` off one and off the
// other must get the same meaning, so the member set is checked rather than
// trusted to stay parallel.
static_assert((sizeof(DLookupResult<void>::m_index) ==
               sizeof(((::dj_lookup_result*)0)->index)),
              "DLookupResult::m_index must match dj_lookup_result::index.");

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_META_LOOKUP_HPP
