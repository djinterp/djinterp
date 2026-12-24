/*******************************************************************************
* djinterp [test]                                                test_object.hpp
*
* The test object: one test element, as a single flat struct.
*   A DTestObject holds one element's own state: its type id, its status, the
* id of its deferred work, and a metadata container the user chooses.
*
*   Type identity. Every DTestObject carries a DTestTypeId, a signed 32-bit
* integer naming the kind of test it is. What kind that id means is resolved
* outside the object, through a DTestKind set held elsewhere (by the tree,
* usually).
*
*   Identity and depth, not stored. A DTestObject carries neither a unique id
* nor a depth. Both are facts of the node's place in the owning tree, not of
* the node: its identity is its address (its path from the root), and its
* depth is that address's length. The owning handler works them out and
* keeps them during the walk; the object knows neither. It follows the formal
* definition, in which a node is anonymous and its address, given by the
* owning queue, is the identity masking and reporting key on.
*
*   The deferred callable. A DTestObject carries a DTestCallableId, an index
* from 1 into a DTestCallableTable (test_callable.hpp) that holds the node's
* deferred work as a `() -> bool` thunk. The node stays flat, trivially
* copyable and constexpr-friendly because the closure is not held in it: it
* names a table row by id alone. k_no_callable (0) means no deferred work;
* such a node is described by its m_status already. The table's owner (the
* builder in test_builder.hpp, or a handler) binds the thunk in the table,
* stores the id on the node with set_callable_id(), and later runs it with
* table.invoke(callable_id()) before writing the verdict on the node with
* evaluate().
*
*   The metadata container. An earlier revision held a name and an options
* pointer in the object; both are gone. In their place is a MetadataContainer
* the user gives, which keeps the metadata_traits and metadata_concepts
* protocol: a nested metadata_container_type, a nested metadata_type, and a
* metadata() that gives the container. The user picks whatever shape fits the
* suite (a string for names, a small struct of name and options, a flat_map
* keyed by tag, a set of integer tags); the object stores it and gives it
* through the protocol, assuming nothing of what it holds. The default is
* DTestMetadata (DBasicMetadata<>), a store of std::string keys and values; it
* is itself general over its key, value and container, and a caller who wants
* another shape gives their own.
*
*   The verdict is derived, not stored. A `bool m_result` sat beside m_status
* until the two proved never to be independent. Every constructor and
* evaluate() wrote them together, so the only way to hold a result that
* disagreed with the status was to call set_status afterwards and strand the
* old verdict on the node, and that stranded value was all the member added.
* The two forks had already split over it: skip() here cleared the verdict as
* it set the status, while C, which had no skip, used set_status(SKIPPED),
* which kept it. One operation, two answers, and nothing comparing them.
* result() and operator bool() now both read `m_status == status_passed`,
* which is what each already gave in every state where the two agreed. The
* accessors stay: is_test_evaluable probes result() and the conversion to
* bool, test_container.hpp defers to that trait, and test_tree.hpp asserts it
* of every element. The member went, not the protocol.
*
*   The protocol. DTestObject keeps the test object protocol is_test_evaluable
* detects: a conversion to bool (the result), status(), result() (derived
* from the status), type_id(), callable_id() and metadata(). Naming,
* messages and options, where a suite needs them, live on the metadata
* container, not on the object.
*
*   Accessors and simple mutators are constexpr where the metadata container
* allows; evaluation is D_TEST_CONSTEXPR (constexpr from C++14). C++11 or
* later; below it this header is empty.
*
* HOW TO USE
* ----------
*     DBasicTest leaf = make_test(kind_id,
*                                 true);
*
*     leaf.metadata().set("name",
*                         "parses empty input");
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/test/cpp/test_object.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.14
*                                                            revised: 2026.12.23
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE METADATA STORE
    ------------------
    1.  DBasicMetadata
2.  THE TEST OBJECT
    ---------------
    1.  DTestObject
3.  THE TEST OBJECT PROTOCOL
    ------------------------
    1.  is_test_evaluable
4.  ALIASES
    -------
    1.  DBasicTest
    2.  DTaggedTest
5.  FACTORIES
    ---------
    1.  make_test
    2.  make_interior
*/

#ifndef DJINTERP_TEST_OBJECT_HPP
#define DJINTERP_TEST_OBJECT_HPP 1

// the floor, for now: below C++11 this file is empty rather than an error
// (README rule 5). Every level compiles first; a port down to C++98 waits
// until something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::is_arithmetic
#include <utility>      // std::declval
#include <vector>       // std::vector
// djinterp
#include "../../../cpp/djinterp.hpp"           // framework root
#include "../../../cpp/meta/kv_pair.hpp"       // DKvPair
#include "../../../cpp/meta/trait_detect.hpp"  // D_TYPE_TRAIT_TRUE
#include "./test_common.hpp"                   // DBasicMetadata, DTestMetadata
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t,
                                                       //   re_std::int32_t


NS_DJINTERP
NS_TEST


//==============================================================================
// 1.  THE METADATA STORE
//==============================================================================

// 1.1    DBasicMetadata
//------------------------------------------------------------------------------
// DBasicMetadata
//   class: a small run-time store of key and value metadata for a test node:
// a flat sequence of DKvPair rows, appended to, and read and updated by key.
// It is enough to carry a DTestObject's name and message until the fuller
// metadata design lands.
//
//   General over its key, value and container. All three are template
// parameters. Their defaults (std::string, std::string, and a std::vector of
// rows) are declared in test_common.hpp, whose DTestMetadata, the store with
// every argument defaulted, is DTestObject's default MetadataContainer (and
// so DBasicTest's); every use spells DTestMetadata, with no angle brackets.
//
//   The protocol. It meets DTestObject's need by giving `value_type`, the row,
// DKvPair<Key, Value>, from which DTestObject takes metadata_type. Its names
// follow std::map's: key_type (Key), mapped_type (Value), value_type (the
// row) and container_type (Container).
//
//   The container. Container must be a sequence of value_type that can be
// appended to and walked (a std::vector, std::deque or std::list of the row).
// Lookup is a linear scan, so an ordered or associative container is neither
// needed nor used.
//
//   The scan compares keys with Key's own operator==. DKvPair's operators
// compile: its == compares the key and the value, and key_eq the key alone,
// as the scan does; the scan calls neither. It makes rows only through the
// value constructor. get() gives a value-initialized mapped_type for a
// missing key, so Value must be default constructible.
//
//   The default arguments are declared once, on the declaration in
// test_common.hpp; this definition leaves them out.
template<typename Key,
         typename Value,
         typename Container>
class DBasicMetadata
{
public:
    // the key, and the value it maps to
    using key_type    = Key;
    using mapped_type = Value;
    // one row, a key and its value: what DTestObject reads as metadata_type
    using value_type     = ::djinterp::DKvPair<Key, Value>;
    // the sequence that holds the rows
    using container_type = Container;

    // 1.1.1
    // Construction

    /**
     * @brief Makes an empty store.
     */
    DBasicMetadata() = default;

    // 1.1.2
    // Reading and writing

    /**
     * @brief Stores `_value` under `_key`, replacing any value there.
     *
     * @warning Allocates when the key is new.
     *
     * @param[in] _key    the key.
     * @param[in] _value  the value.
     */
    void set(
        const key_type&    _key,
        const mapped_type& _value
    )
    {
        // an existing row takes the new value
        for (value_type& entry : m_entries)
        {
            if (entry.key == _key)
            {
                entry.value = _value;

                return;
            }
        }

        m_entries.push_back(value_type(_key,
                                       _value));

        return;
    }

    /**
     * @brief Gives the value stored under `_key`.
     *
     * @param[in] _key  the key.
     * @return the value, or a value-initialized mapped_type when the key is
     *         absent.
     */
    mapped_type get(
        const key_type& _key
    ) const
    {
        // the first row with the key
        for (const value_type& entry : m_entries)
        {
            if (entry.key == _key)
            {
                return entry.value;
            }
        }

        return mapped_type();
    }

    /**
     * @brief Says whether a value is stored under `_key`.
     *
     * @param[in] _key  the key.
     * @return `true` when one is.
     */
    bool contains(
        const key_type& _key
    ) const
    {
        // any row with the key
        for (const value_type& entry : m_entries)
        {
            if (entry.key == _key)
            {
                return true;
            }
        }

        return false;
    }

    /**
     * @brief Gives how many rows the store holds.
     *
     * @return the count.
     */
    std::size_t size() const D_NOEXCEPT
    {
        return m_entries.size();
    }

private:
    container_type m_entries;  // the rows
};


//==============================================================================
// 2.  THE TEST OBJECT
//==============================================================================

// 2.1    DTestObject
//------------------------------------------------------------------------------
// DTestObject
//   struct: one test element: its type id, its status, the id of its deferred
// work, and a metadata container the user picks with MetadataContainer.
// StatusType is the arithmetic type of its status codes (re_std::uint8_t by
// default); MetadataContainer is any type keeping the metadata_traits and
// metadata_concepts protocol (DTestMetadata by default), stored in the object
// and given by metadata(); Options is a tail of option policies, kept for
// mixing a policy into one instantiation.
//
//   A name, a message, options or tags, anything the members below do not
// cover, live on the metadata container. What the node is in the tree (its
// rank, whether it is a leaf) is not stored: a DTestKind set held by the tree
// resolves it, and alone, the type id is the rank. Where the node is (its
// address, its depth) is not stored either: a node is anonymous, and the
// owning handler gives and keeps its address, whose length is its depth, as
// it walks the tree.
//
//   Its deferred work is named by a DTestCallableId into a DTestCallableTable;
// k_no_callable means none. The node keeps only the id, never the closure, so
// it stays flat and trivially copyable.
//
//     DTestObject<> test(42);
//
//     test.evaluate(1 + 1 == 2);
//     test.metadata().set("name",
//                         "my test");
template<typename    StatusType        = re_std::uint8_t,
         typename    MetadataContainer = DTestMetadata,
         typename... Options>
struct DTestObject
{
    static_assert(std::is_arithmetic<StatusType>::value,
                  "`StatusType` must be an arithmetic type.");

    using status_type = StatusType;
    // the metadata protocol: a consumer asking for metadata_container_type_t
    // or metadata_type_t of a DTestObject finds them here
    using metadata_container_type = MetadataContainer;
    using metadata_type           = typename MetadataContainer::value_type;

    // the status codes
    static D_CONSTEXPR status_type status_passed  = static_cast<status_type>(0);
    static D_CONSTEXPR status_type status_failed  = static_cast<status_type>(1);
    static D_CONSTEXPR status_type status_skipped = static_cast<status_type>(2);
    static D_CONSTEXPR status_type status_pending = static_cast<status_type>(3);
    static D_CONSTEXPR status_type status_error   = static_cast<status_type>(4);

    // 2.1.1
    // Construction

    /**
     * @brief Makes a pending object of type id 0, with empty metadata.
     */
    D_CONSTEXPR
    DTestObject() D_NOEXCEPT_IF(
        std::is_nothrow_default_constructible<metadata_container_type>::value)
        : m_status(status_pending),
          m_type_id(0),
          m_callable_id(k_no_callable),
          m_metadata()
    {}

    /**
     * @brief Makes a pending object of type id `_type_id`, with empty
     *        metadata.
     *
     * @param[in] _type_id  its type id.
     */
    D_CONSTEXPR explicit
    DTestObject(
        DTestTypeId _type_id
    ) D_NOEXCEPT_IF(
        std::is_nothrow_default_constructible<
            metadata_container_type>::value)
        : m_status(status_pending),
          m_type_id(_type_id),
          m_callable_id(k_no_callable),
          m_metadata()
    {}

    /**
     * @brief Makes an evaluated object of type id `_type_id`, with empty
     *        metadata.
     *
     * @param[in] _type_id  its type id.
     * @param[in] _result   `true` for passed, `false` for failed.
     */
    D_CONSTEXPR
    DTestObject(
        DTestTypeId _type_id,
        bool        _result
    ) D_NOEXCEPT_IF(
        std::is_nothrow_default_constructible<metadata_container_type>::value)
        : m_status(_result ? status_passed : status_failed),
          m_type_id(_type_id),
          m_callable_id(k_no_callable),
          m_metadata()
    {}

    /**
     * @brief Makes an evaluated object of type id `_type_id`, with a copy of
     *        `_metadata`.
     *
     * @param[in] _type_id   its type id.
     * @param[in] _result    `true` for passed, `false` for failed.
     * @param[in] _metadata  its metadata, copied.
     */
    D_CONSTEXPR
    DTestObject(
        DTestTypeId                    _type_id,
        bool                           _result,
        const metadata_container_type& _metadata
    )
        : m_status(_result ? status_passed : status_failed),
          m_type_id(_type_id),
          m_callable_id(k_no_callable),
          m_metadata(_metadata)
    {}

    /**
     * @brief Makes an evaluated object of type id `_type_id`, with
     *        `_metadata` moved in.
     *
     * @param[in]     _type_id   its type id.
     * @param[in]     _result    `true` for passed, `false` for failed.
     * @param[in,out] _metadata  its metadata, moved from.
     */
    D_CONSTEXPR
    DTestObject(
        DTestTypeId               _type_id,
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

    // 2.1.2
    // The protocol

    /**
     * @brief Gives the verdict: whether the object passed.
     *
     * @return `true` when its status is passed.
     */
    D_CONSTEXPR
    operator bool() const D_NOEXCEPT
    {
        return (m_status == status_passed);
    }

    /**
     * @brief Gives the status.
     *
     * @return the status code.
     */
    D_CONSTEXPR
    status_type status() const D_NOEXCEPT
    {
        return m_status;
    }

    /**
     * @brief Gives the verdict, derived from the status.
     *
     * @return `true` when its status is passed.
     *
     * Derived, not stored. It stays because is_test_evaluable probes for it
     * and DTestTree asserts that protocol of every element; what went away is
     * the member behind it, not the accessor.
     */
    D_CONSTEXPR
    bool result() const D_NOEXCEPT
    {
        return (m_status == status_passed);
    }

    /**
     * @brief Says whether the object passed.
     *
     * @return `true` when its status is passed.
     */
    D_CONSTEXPR
    bool passed() const D_NOEXCEPT
    {
        return (m_status == status_passed);
    }

    /**
     * @brief Says whether the object failed.
     *
     * @return `true` when its status is failed.
     */
    D_CONSTEXPR
    bool failed() const D_NOEXCEPT
    {
        return (m_status == status_failed);
    }

    // 2.1.3
    // Evaluation

    /**
     * @brief Sets the status from a result.
     *
     * @param[in] _result  `true` for passed, `false` for failed.
     */
    D_TEST_CONSTEXPR
    void evaluate(
        bool _result
    ) D_NOEXCEPT
    {
        m_status = _result ? status_passed : status_failed;

        return;
    }

    /**
     * @brief Marks the object skipped, on purpose.
     */
    D_TEST_CONSTEXPR
    void skip() D_NOEXCEPT
    {
        m_status = status_skipped;

        return;
    }

    /**
     * @brief Sets the status.
     *
     * @param[in] _status  the status code.
     */
    D_TEST_CONSTEXPR
    void set_status(
        status_type _status
    ) D_NOEXCEPT
    {
        m_status = _status;

        return;
    }

    // 2.1.4
    // Type identity

    /**
     * @brief Gives the type id.
     *
     * @return the type id: alone, the rank in tree order; with a DTestKind set
     *         attached to the tree, resolved through it.
     */
    D_CONSTEXPR
    DTestTypeId type_id() const D_NOEXCEPT
    {
        return m_type_id;
    }

    /**
     * @brief Sets the type id.
     *
     * @param[in] _type_id  the type id.
     */
    D_TEST_CONSTEXPR
    void set_type_id(
        DTestTypeId _type_id
    ) D_NOEXCEPT
    {
        m_type_id = _type_id;

        return;
    }

    // 2.1.5
    // The deferred callable

    /**
     * @brief Gives the id of the node's deferred thunk in its
     *        DTestCallableTable.
     *
     * @return the id, or k_no_callable when the node has no deferred work.
     */
    D_CONSTEXPR
    DTestCallableId callable_id() const D_NOEXCEPT
    {
        return m_callable_id;
    }

    /**
     * @brief Says whether the node names a deferred thunk.
     *
     * @return `true` when its id is not k_no_callable.
     */
    D_CONSTEXPR
    bool has_callable() const D_NOEXCEPT
    {
        return (m_callable_id != k_no_callable);
    }

    /**
     * @brief Binds the node to a table row by id.
     *
     * @param[in] _id  the id DTestCallableTable::add() gave, or k_no_callable
     *                 to free the node of deferred work.
     */
    D_TEST_CONSTEXPR
    void set_callable_id(
        DTestCallableId _id
    ) D_NOEXCEPT
    {
        m_callable_id = _id;

        return;
    }

    // 2.1.6
    // Metadata

    /**
     * @brief Gives the metadata container, whose shape is the user's.
     *
     * @return the container.
     */
    D_TEST_CONSTEXPR
    metadata_container_type& metadata() D_NOEXCEPT
    {
        return m_metadata;
    }

    /**
     * @brief Gives the metadata container, read-only.
     *
     * @return the container.
     */
    D_CONSTEXPR
    const metadata_container_type& metadata() const D_NOEXCEPT
    {
        return m_metadata;
    }

    /**
     * @brief Replaces the metadata with a copy of `_metadata`.
     *
     * @param[in] _metadata  the metadata.
     */
    void set_metadata(
        const metadata_container_type& _metadata
    )
    {
        m_metadata = _metadata;

        return;
    }

    /**
     * @brief Replaces the metadata with `_metadata`, moved in.
     *
     * @param[in,out] _metadata  the metadata, moved from.
     */
    void set_metadata(
        metadata_container_type&& _metadata
    ) D_NOEXCEPT_IF(
        std::is_nothrow_move_assignable<
            metadata_container_type>::value)
    {
        m_metadata = static_cast<metadata_container_type&&>(_metadata);

        return;
    }

    // 2.1.7
    // Storage

    status_type             m_status;       // the status code
    DTestTypeId             m_type_id;      // the kind of test
    DTestCallableId         m_callable_id;  // its deferred work, or none
    metadata_container_type m_metadata;     // the user's metadata
};


//==============================================================================
// 3.  THE TEST OBJECT PROTOCOL
//==============================================================================

// 3.1    is_test_evaluable
//------------------------------------------------------------------------------
// is_test_evaluable
//   trait: true when Type keeps the test object protocol, what a runner needs
// to evaluate a node and read how it went: a conversion to bool (the
// result), status(), result(), type_id(), callable_id() and metadata(). It is
// probed on a const lvalue, so a const element answers as its bare type does.
// test_container.hpp and DTestTree's build surface use it as the element's
// protocol (it was test_object_traits.hpp's, folded in here).
//
//   The conversion is probed with static_cast<bool>, so the probe holds
// whether or not operator bool is later made explicit.
D_TYPE_TRAIT_TRUE(is_test_evaluable,
                  decltype(static_cast<bool>(std::declval<const Type&>())),
                  decltype(std::declval<const Type&>().status()),
                  decltype(std::declval<const Type&>().result()),
                  decltype(std::declval<const Type&>().type_id()),
                  decltype(std::declval<const Type&>().callable_id()),
                  decltype(std::declval<const Type&>().metadata()))


//==============================================================================
// 4.  ALIASES
//==============================================================================

// 4.1    DBasicTest
//------------------------------------------------------------------------------
// DBasicTest
//   type: the default test object: a re_std::uint8_t status, and the default
// DTestMetadata store for name and message strings. It is DTestObject<>, so
// it is the same type as any DTestObject<re_std::uint8_t> elsewhere in the
// framework.
using DBasicTest = DTestObject<>;

// 4.2    DTaggedTest
//------------------------------------------------------------------------------
// DTaggedTest
//   type: a test object whose metadata is a plain list of integer tags in
// place of the default store, for a suite that classifies nodes by number
// instead of by key.
using DTaggedTest = DTestObject<re_std::uint8_t,
                                std::vector<re_std::int32_t>>;


//==============================================================================
// 5.  FACTORIES
//==============================================================================

// 5.1    make_test
//------------------------------------------------------------------------------

/**
 * @brief Makes an evaluated DBasicTest.
 *
 * @param[in] _type_id  its type id.
 * @param[in] _result   `true` for passed, `false` for failed.
 * @return the test.
 */
D_INLINE
DBasicTest
make_test(
    DTestTypeId _type_id,
    bool        _result
) D_NOEXCEPT
{
    return DBasicTest(_type_id,
                      _result);
}

// 5.2    make_interior
//------------------------------------------------------------------------------

/**
 * @brief Makes a pending DBasicTest of type id `_type_id`.
 *
 * @param[in] _type_id  its type id.
 * @pre `_type_id` is an interior kind in the caller's DTestKind set.
 * @return the test.
 */
D_INLINE
DBasicTest
make_interior(
    DTestTypeId _type_id
) D_NOEXCEPT
{
    DBasicTest t(_type_id);

    t.set_status(DBasicTest::status_pending);

    return t;
}

/**
 * @brief Makes a pending DBasicTest of type id `_type_id`, named `_name`
 *        under its "name" key.
 *
 * @warning Allocates: setting a metadata entry may.
 *
 * @param[in] _type_id  its type id.
 * @param[in] _name     its name; nullptr for none.
 * @pre `_type_id` is an interior kind in the caller's DTestKind set.
 * @return the test.
 */
D_INLINE
DBasicTest
make_interior(
    DTestTypeId _type_id,
    const char* _name
)
{
    DBasicTest t(_type_id);

    t.set_status(DBasicTest::status_pending);

    // a name, when there is one
    if (_name != nullptr)
    {
        t.metadata().set("name",
                         _name);
    }

    return t;
}

NS_END  // test
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_TEST_OBJECT_HPP
