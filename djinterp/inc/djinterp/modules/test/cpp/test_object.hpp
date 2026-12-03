/*******************************************************************************
* djinterp [cpp][test]                                           test_object.hpp
*
*   Unified test object for the DTest framework.  A single flat struct
* holding the per-instance state of one test element: type identity,
* result, status, and a user-supplied metadata container.
*
* TYPE IDENTITY
* -------------
*   Every DTestObject carries a DTestTypeId - a signed 32-bit integer
* that identifies the kind of test it represents.  Resolution of that
* id to a kind classification is handled outside DTestObject, via the
* test_kind set wrapper held elsewhere (typically by the tree).
*
* IDENTITY AND DEPTH (NOT STORED)
* -------------------------------
*   A DTestObject carries neither a unique id nor a depth.  Both are
* facts of a node's position within the owning tree, not properties of
* the node itself: structural identity is the node's address (its path
* from the root) and depth is that address's length.  The owning test
* handler computes and tracks them during the tree walk; DTestObject is
* ignorant of either.  This mirrors the formal definition, in which a
* node is anonymous and its address - conferred by the owning queue -
* is the identity that masking and reporting key on.
*
* DEFERRED-CALLABLE HANDLE
* ------------------------
*   A DTestObject carries a DTestCallableId - a 1-based index into an
* out-of-line DTestCallableTable (test_callable.hpp) holding the node's
* deferred boolean work as a `() -> bool` thunk.  The node stays flat,
* trivially copyable, and constexpr-friendly precisely because the closure
* does not live inline: the node references a table row by id only.  The
* reserved id k_no_callable (0) means "no deferred work" - such a node is
* already fully described by its m_status.  The table's owner
* (the builder in test_builder.hpp, or a handler) binds the thunk via the
* table, stores the issued id on the node with set_callable_id(), and
* later runs it with table.invoke(callable_id()) before writing the
* verdict onto the node via evaluate().
*
* METADATA CONTAINER
* ------------------
*   In the previous revision the DTestObject held two non-owning
* pointers - a const char* name and a const dtest_option_set* options
* pointer - inline.  Both have been removed.  In their place is a
* user-supplied MetadataContainer member that adheres to the
* metadata_traits / metadata_concepts protocol:
*     - metadata_container_type   nested alias
*     - metadata_type             nested alias
*     - metadata()                accessor returning the container
*
*   The user chooses whatever shape of metadata best fits their
* suite: a flat string for names, a small struct holding name +
* options, a flat_map keyed by string tag, a set of integer tags,
* etc.  DTestObject stores it directly and exposes it through the
* canonical metadata protocol.
*
*   No assumptions about metadata content are baked in.  The
* default container is `DTestMetadata` - DBasicMetadata<> - a
* std::string-keyed key/value store; it is itself agnostic over
* key, mapped value, and backing container, and callers that need
* a different shape substitute their own metadata container.
*
* THE VERDICT IS DERIVED, NOT STORED
* ----------------------------------
*   A `bool m_result` sat beside m_status until the two proved never to be
* independent.  Every constructor and evaluate() wrote them in lockstep, so the
* only way to hold a result disagreeing with the status was to call set_status
* afterwards and strand the old verdict on the node - and that stranded value
* was the whole of what the member added.
*
*   The two forks had already diverged over it.  skip() here cleared the
* verdict as it set the status; C had no skip, so the same operation was
* set_status(SKIPPED), which preserved it.  One operation, two answers, nothing
* comparing them.  result() and operator bool() now both read
* `m_status == status_passed`, which is what every one of them already returned
* in every state the two agreed on.
*
*   The accessors stay on the surface: is_test_evaluable probes result() and
* the boolean conversion structurally, test_container.hpp defers to that trait
* and test_tree.hpp static-asserts it on every element.  What was removed is
* the member, not the protocol.
*
* TEST OBJECT PROTOCOL
* --------------------
*   DTestObject satisfies the test object protocol detected by
* test_object_traits.hpp:
*     - operator bool()    boolean conversion (result)
*     - status()           status accessor
*     - result()           verdict accessor, derived from status
*     - type_id()          DTestTypeId accessor
*     - callable_id()      deferred-callable id accessor
*     - metadata()         metadata container accessor
*
*   Naming, messaging, and option access - if needed - live on the
* metadata container the user supplied, not on DTestObject itself.
*
* CONSTEXPR
* ---------
*   Accessors and simple mutators are constexpr where the metadata
* container permits.  Evaluation is D_TEST_CONSTEXPR (constexpr on
* C++14+).
*
* PORTABILITY
* -----------
*   C++11 minimum.
*
* HOW TO USE
* ----------
*     basic_test leaf = make_test(kind_id, true);
*
*     leaf.metadata().set("name", "parses empty input");
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header.
*
*
* path:      /inc/djinterp/modules/test/cpp/test_object.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.14
*                                                            revised: 2026.10.02
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
I.    test object
      -----------

II.   test object protocol
      --------------------

III.  convenience aliases
      -------------------

IV.   factory functions
      -----------------
*/

#ifndef DJINTERP_TEST_OBJECT_HPP
#define DJINTERP_TEST_OBJECT_HPP 1

// FLOOR, FOR NOW: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <string>       // unused here
#include <type_traits>  // std::is_arithmetic
#include <utility>      // std::declval
#include <vector>       // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"     // framework root
#include "../../../cpp/meta/kv_pair.hpp" // DKvPair
#include "../../../cpp/meta/trait_detect.hpp" // D_TYPE_TRAIT_TRUE
#include "./test_common.hpp"             // DBasicMetadata, DTestMetadata
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t,
                                                       // int32_t


NS_DJINTERP
NS_TEST


///////////////////////////////////////////////////////////////////////////////
///                I.   TEST OBJECT                                         ///
///////////////////////////////////////////////////////////////////////////////

// DBasicMetadata
//   class: minimal runtime key/value metadata store for a test node - a flat,
// back-insertable sequence of DKvPair rows, queried and updated by key.  Just
// enough to carry name / message strings on a DTestObject until the fuller
// key-value metadata design lands.
//
//   AGNOSTIC OVER KEY / VALUE / CONTAINER:
//   The key type, the mapped value type, and the backing container are all
// template parameters.  Their defaults (std::string / std::string /
// std::vector<row>) are declared in test_common.hpp, whose all-defaulted
// alias `DTestMetadata` is the default MetadataContainer for DTestObject
// (and therefore for basic_test) - which is why every use site keeps spelling
// `DTestMetadata` with no angle brackets.
//
//   PROTOCOL:
//   Satisfies DTestObject's container requirement by exposing `value_type` -
// the ROW type, DKvPair<Key, Value> - from which DTestObject derives
// metadata_type.  The parameter names follow the std::map vocabulary:
// key_type (Key), mapped_type (Value), value_type (the row), and
// container_type (Container).
//
//   CONTAINER CONTRACT:
//   Container must be a back-insertable, range-iterable sequence of
// value_type (e.g. std::vector / std::deque / std::list of the row).  Lookup
// is a linear scan, so ordered/associative containers are neither required
// nor exploited.
//
//   NOTE: the scan compares KEYS directly (via Key's own operator==); it
// deliberately never invokes DKvPair's relational operators (which are
// presently ill-formed when instantiated), constructing rows through the
// value constructor only.  get() returns a value-initialized mapped_type on a
// miss, so Value must be default-constructible.
//
//   The default template arguments are declared once, on the forward
// declaration in test_common.hpp; this definition intentionally omits them.
template<typename Key,
         typename Value,
         typename Container>
class DBasicMetadata
{
public:
    // key_type / mapped_type
    //   type: the metadata key type and the mapped value type.
    using key_type    = Key;
    using mapped_type = Value;

    // value_type
    //   type: one metadata row, a Key key / Value value pair.  This is the
    // element type DTestObject reads as its metadata_type.
    using value_type = ::djinterp::DKvPair<Key, Value>;

    // container_type
    //   type: the backing sequence that holds the value_type rows.
    using container_type = Container;

    DBasicMetadata() = default;

    // set
    //   inserts or overwrites the value stored under _key.
    void set(
        const key_type&    _key,
        const mapped_type& _value
    )
    {
        for (value_type& _entry : m_entries)
        {
            if (_entry.key == _key)
            {
                _entry.value = _value;

                return;
            }
        }

        m_entries.push_back(value_type(_key, _value));

        return;
    }

    // get
    //   returns the value stored under _key, or a value-initialized
    // mapped_type if the key is absent.
    mapped_type get(
        const key_type& _key
    ) const
    {
        for (const value_type& _entry : m_entries)
        {
            if (_entry.key == _key)
            {
                return _entry.value;
            }
        }

        return mapped_type();
    }

    // contains
    //   true iff an entry is stored under _key.
    bool contains(
        const key_type& _key
    ) const
    {
        for (const value_type& _entry : m_entries)
        {
            if (_entry.key == _key)
            {
                return true;
            }
        }

        return false;
    }

    // size
    //   number of stored entries.
    std::size_t size() const D_NOEXCEPT
    {
        return m_entries.size();
    }

private:
    container_type m_entries;
};


// DTestObject
//   struct: unified test element.  Holds type identity, result,
// status, and a user-supplied metadata container.
//
//   Naming, message, options, tags - any classification not
// covered by the explicit members - live on the metadata
// container the user picks via MetadataContainer.
//
//   Structural classification (rank, leaf/interior) is NOT
// stored here.  It is resolved through a test_kind set held by
// the tree; in isolation, the DTestTypeId acts as the rank.
//
//   Structural POSITION (address, depth) is NOT stored here
// either.  A node is anonymous: it carries no unique id and no
// depth.  Identity is the node's address and depth is that
// address's length, both conferred and tracked by the owning
// test handler as it walks the tree.  DTestObject is ignorant
// of either.
//
//   DEFERRED WORK: a DTestObject carries a DTestCallableId
// referencing its deferred thunk in an out-of-line
// DTestCallableTable; k_no_callable means none.  The node
// stores only the id, never the closure, so it stays flat and
// trivially copyable.
//
// Template parameters:
//   StatusType         - arithmetic type for status codes.
//                        Default: re_std::uint8_t.
//   MetadataContainer - any type adhering to metadata_traits /
//                        metadata_concepts.  Stored in-line and
//                        exposed through metadata().
//                        Default: DTestMetadata.
//   Options...        - tail option-policy pack (reserved for
//                        per-instantiation policy mix-in).
//
// Usage:
//   DTestObject<> t(42);
//   t.evaluate(1 + 1 == 2);
//   t.metadata().set("name", "my test");
//   if (t.passed()) { ... }
template<typename    StatusType         = re_std::uint8_t,
         typename    MetadataContainer = DTestMetadata,
         typename... Options>
struct DTestObject
{
    static_assert(std::is_arithmetic<StatusType>::value,
                  "`StatusType` must be an arithmetic type.");

    //  type aliases
    using status_type             = StatusType;

    // metadata protocol exposure
    //   These aliases satisfy metadata_traits and the
    // metadata_concepts protocol: any consumer querying for
    // metadata_container_type_t / metadata_type_t against a
    // DTestObject instantiation will find them here.
    using metadata_container_type = MetadataContainer;
    using metadata_type           = typename MetadataContainer::value_type;

    // status constants
    static D_CONSTEXPR status_type status_passed  = static_cast<status_type>(0);
    static D_CONSTEXPR status_type status_failed  = static_cast<status_type>(1);
    static D_CONSTEXPR status_type status_skipped = static_cast<status_type>(2);
    static D_CONSTEXPR status_type status_pending = static_cast<status_type>(3);
    static D_CONSTEXPR status_type status_error   = static_cast<status_type>(4);

    // -----------------------------------------------------------------
    //  construction
    // -----------------------------------------------------------------

    // default: pending, type id 0, default-constructed metadata
    D_CONSTEXPR DTestObject() D_NOEXCEPT_IF(
        std::is_nothrow_default_constructible<metadata_container_type>::value)
        : m_status(status_pending),
          m_type_id(0),
          m_callable_id(k_no_callable),
          m_metadata()
    {}

    // from type id
    D_CONSTEXPR explicit DTestObject(
        DTestTypeId _type_id
    ) D_NOEXCEPT_IF(
        std::is_nothrow_default_constructible<
            metadata_container_type>::value)
        : m_status(status_pending),
          m_type_id(_type_id),
          m_callable_id(k_no_callable),
          m_metadata()
    {}

    // from type id and result
    D_CONSTEXPR DTestObject(
        DTestTypeId _type_id,
        bool         _result
    ) D_NOEXCEPT_IF(
        std::is_nothrow_default_constructible<metadata_container_type>::value)
        : m_status(_result ? status_passed : status_failed),
          m_type_id(_type_id),
          m_callable_id(k_no_callable),
          m_metadata()
    {}

    // from type id, result, and metadata (copy)
    D_CONSTEXPR DTestObject(
        DTestTypeId                   _type_id,
        bool                           _result,
        const metadata_container_type& _metadata
    )
        : m_status(_result ? status_passed : status_failed),
          m_type_id(_type_id),
          m_callable_id(k_no_callable),
          m_metadata(_metadata)
    {}

    // from type id, result, and metadata (move)
    D_CONSTEXPR DTestObject(
        DTestTypeId              _type_id,
        bool                      _result,
        metadata_container_type&& _metadata
    ) D_NOEXCEPT_IF(
        std::is_nothrow_move_constructible<
            metadata_container_type>::value)
        : m_status(_result ? status_passed : status_failed),
          m_type_id(_type_id),
          m_callable_id(k_no_callable),
          m_metadata(static_cast<metadata_container_type&&>(_metadata))
    {}


    // -----------------------------------------------------------------
    //  test object protocol
    // -----------------------------------------------------------------

    D_CONSTEXPR
    operator bool() const D_NOEXCEPT
    {
        return (m_status == status_passed);
    }

    D_CONSTEXPR status_type
    status() const D_NOEXCEPT
    {
        return m_status;
    }

    //   DERIVED, NOT STORED.  Kept on the surface because is_test_evaluable
    // probes for it and test_tree static-asserts that protocol on every
    // element; what went away is the member behind it, not the accessor.
    D_CONSTEXPR bool
    result() const D_NOEXCEPT
    {
        return (m_status == status_passed);
    }

    D_CONSTEXPR bool
    passed() const D_NOEXCEPT
    {
        return (m_status == status_passed);
    }

    D_CONSTEXPR bool
    failed() const D_NOEXCEPT
    {
        return (m_status == status_failed);
    }


    // -----------------------------------------------------------------
    //  evaluation
    // -----------------------------------------------------------------

    // evaluate
    //   sets the result and derives status from it.
    D_TEST_CONSTEXPR void
    evaluate(
        bool _result
    ) D_NOEXCEPT
    {
        m_status = _result ? status_passed : status_failed;

        return;
    }

    // skip
    //   marks this test as intentionally skipped.
    D_TEST_CONSTEXPR void
    skip() D_NOEXCEPT
    {
        m_status = status_skipped;

        return;
    }

    // set_status
    D_TEST_CONSTEXPR void
    set_status(
        status_type _status
    ) D_NOEXCEPT
    {
        m_status = _status;

        return;
    }


    // -----------------------------------------------------------------
    //  type identity
    // -----------------------------------------------------------------

    // type_id
    //   returns the DTestTypeId for this object.  In isolation
    // this doubles as a numeric rank for tree ordering; when a
    // test_kind set is attached to the tree the id resolves
    // through it.
    D_CONSTEXPR DTestTypeId
    type_id() const D_NOEXCEPT
    {
        return m_type_id;
    }

    // set_type_id
    D_TEST_CONSTEXPR void
    set_type_id(
        DTestTypeId _type_id
    ) D_NOEXCEPT
    {
        m_type_id = _type_id;

        return;
    }


    // -----------------------------------------------------------------
    //  deferred-callable handle
    // -----------------------------------------------------------------

    // callable_id
    //   returns the id of this node's deferred thunk in the
    // out-of-line DTestCallableTable, or k_no_callable when the
    // node carries no deferred work.
    D_CONSTEXPR DTestCallableId
    callable_id() const D_NOEXCEPT
    {
        return m_callable_id;
    }

    // has_callable
    //   true iff this node references a deferred thunk (its id is
    // not the k_no_callable sentinel).
    D_CONSTEXPR bool
    has_callable() const D_NOEXCEPT
    {
        return (m_callable_id != k_no_callable);
    }

    // set_callable_id
    //   binds this node to a table row by id.  The id is the value
    // issued by DTestCallableTable::add(); pass k_no_callable to
    // detach the node from any deferred work.
    D_TEST_CONSTEXPR void
    set_callable_id(
        DTestCallableId _id
    ) D_NOEXCEPT
    {
        m_callable_id = _id;

        return;
    }


    // -----------------------------------------------------------------
    //  metadata access (metadata_traits / metadata_concepts protocol)
    // -----------------------------------------------------------------

    // metadata
    //   returns a mutable reference to the metadata container.
    // The container's shape is entirely user-controlled; this
    // type makes no assumptions about its contents.
    D_TEST_CONSTEXPR metadata_container_type&
    metadata() D_NOEXCEPT
    {
        return m_metadata;
    }

    // metadata (const)
    D_CONSTEXPR const metadata_container_type&
    metadata() const D_NOEXCEPT
    {
        return m_metadata;
    }

    // set_metadata
    //   assigns a new metadata container by copy.
    void
    set_metadata(
        const metadata_container_type& _metadata
    )
    {
        m_metadata = _metadata;

        return;
    }

    // set_metadata
    //   assigns a new metadata container by move.
    void
    set_metadata(
        metadata_container_type&& _metadata
    ) D_NOEXCEPT_IF(
        std::is_nothrow_move_assignable<
            metadata_container_type>::value)
    {
        m_metadata = static_cast<metadata_container_type&&>(_metadata);

        return;
    }


    // -----------------------------------------------------------------
    //  storage
    // -----------------------------------------------------------------

    status_type             m_status;
    DTestTypeId            m_type_id;
    DTestCallableId        m_callable_id;
    metadata_container_type m_metadata;
};


///////////////////////////////////////////////////////////////////////////////
///                II.  TEST OBJECT PROTOCOL                                 ///
///////////////////////////////////////////////////////////////////////////////

// is_test_evaluable
//   trait: true iff `Type` satisfies the test object protocol - the
// surface a runner needs to evaluate a node and read its outcome:
// boolean conversion (result), status(), result(), type_id(),
// callable_id(), and metadata().  Probed on a const lvalue, so a
// const-qualified element agrees with its bare form.  This is the
// element-level protocol reused by test_container.hpp and the
// test_tree build surface (originally in test_object_traits.hpp,
// folded in here).
//
//   The boolean probe uses static_cast<bool> rather than a bare
// conversion so it holds whether or not operator bool is later
// marked explicit.
D_TYPE_TRAIT_TRUE(is_test_evaluable,
    decltype(static_cast<bool>(std::declval<const Type&>())),
    decltype(std::declval<const Type&>().status()),
    decltype(std::declval<const Type&>().result()),
    decltype(std::declval<const Type&>().type_id()),
    decltype(std::declval<const Type&>().callable_id()),
    decltype(std::declval<const Type&>().metadata()))


///////////////////////////////////////////////////////////////////////////////
///                III. CONVENIENCE ALIASES                                  ///
///////////////////////////////////////////////////////////////////////////////

// basic_test
//   type: default test object - uint8 status and the default
// DTestMetadata key/value container carrying name / message strings.
// Equivalent to DTestObject<>, so it stays the same type as any
// DTestObject<uint8> signature elsewhere in the framework.
using basic_test = DTestObject<>;

// DTaggedTest
//   type: test object using a plain integer-tag list as its metadata
// container instead of the default key/value store - for suites that
// classify nodes by numeric tag rather than by string key.
using DTaggedTest = DTestObject<re_std::uint8_t,
                                std::vector<re_std::int32_t>>;


///////////////////////////////////////////////////////////////////////////////
///                IV.  FACTORY FUNCTIONS                                    ///
///////////////////////////////////////////////////////////////////////////////

// make_test
//   function: creates a basic_test from a type id and result.
D_INLINE
basic_test make_test(
    DTestTypeId _type_id,
    bool        _result
) D_NOEXCEPT
{
    return basic_test(_type_id, _result);
}

// make_interior
//   function: creates a pending object of the given type.
// The caller is responsible for ensuring _type_id corresponds
// to an interior kind in their test_kind set.
D_INLINE
basic_test make_interior(
    DTestTypeId _type_id
) D_NOEXCEPT
{
    basic_test t(_type_id);
    t.set_status(basic_test::status_pending);

    return t;
}

// make_interior (named)
//   function: creates a pending object of the given type and stores
// _name under the "name" metadata key.  Not D_NOEXCEPT: setting a
// metadata entry may allocate.
D_INLINE
basic_test make_interior(
    DTestTypeId _type_id,
    const char* _name
)
{
    basic_test t(_type_id);
    t.set_status(basic_test::status_pending);

    if (_name != nullptr)
    {
        t.metadata().set("name", _name);
    }

    return t;
}


NS_END  // test
NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_TEST_OBJECT_HPP
