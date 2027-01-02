/*******************************************************************************
* djinterp [db]                                                   neo4j_face.hpp
*
* The C++ face of djinterp's Neo4j layer.
*   face::DNeo4j owns a handle, the layer's struct dj_neo4j, and closes it when
* it goes; every function of the layer (neo4j.h) that takes a handle is a member
* of the same name, the handle argument dropped, each with its C function's
* contract:
*     face::DNeo4j db;
*     if (db.connect_uri("neo4j://db.example:7687") == 0)
*     {
*         face::DTransaction<face::DNeo4j> work(db);
*
*         db.execf("CREATE (:Person {name: %Q})", "Ada");
*         work.commit();
*     }
* Results are the layer's: 0, the server's failure as a number, a failure of the
* connection's, or a negative D_DB_*. Functions that need no handle are static.
* db_face.hpp describes what the face adds, how strings, lists and text cross
* it, and what each language level adds beside the exact forms.
*   VALUES. Neo4j's values are typed, and so are their C++ forms. What a
* statement is given takes its type from the argument's: a face::DNeo4jParameter
* is a name and a value made from a bool, an integer, a double, a text or a
* value of the layer's own, and refuses, when it is compiled, what has no one
* meaning there: a pointer, which would else be a bool; a character; an unsigned
* integer that may pass Neo4j's signed 64 bits. From C++11 they are written
* where they are passed:
*     db.exec_params("CREATE (:Person {name: $name, born: $born})",
*                    { { "name", "Ada" }, { "born", 1815 } });
* What a statement returns is read through a face::DNeo4jValueView, whose
* conversions say when a value is of another type, and kept in a
* face::DNeo4jValue, which owns a copy.
*   face::DNeo4jCursor owns a cursor and closes it when it goes; query_cursor
* fills one, and every function of neo4j_cursor.h that takes a cursor is its
* member, the "cursor_" of its name dropped:
*     face::DNeo4jCursor           people;
*     const struct dj_neo4j_value* person = 0;
*     std::string                  name;
*     db.query_cursor(people, "MATCH (p:Person) RETURN p");
*     while ( (people.next(person) == 0) && (person) )
*     {
*         face::DNeo4jValueView(person).find("name").to_text(name);
*     }
*   connect, connect_uri, connect_with and adopt replace the handle only when
* they succeed; a failure leaves the face as it was, and connect_with puts the
* reason in the text, where one is given. A member called on a face with no
* handle passes NULL to the layer, which answers D_DB_INVALID_ARGUMENT, or
* false, 0 or NULL. A transaction's mode, for face::DTransaction, is its
* options, or NULL for one that may write. Neo4j has no savepoints, so
* face::DSavepoint guards none. From C++11 transact takes any callable, and what
* it throws rolls the transaction back and goes on to the caller.
*   The members that forward keep the C functions' contracts, in the headers
* each part names; the ones that own, connect, adopt or close carry their own.
* Each is written by hand.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/neo4j/neo4j_face.hpp"
*     using namespace djinterp::db;
*     std::vector<std::string> labels;
*     db.list_labels(labels);
*     for (std::size_t i = 0; i < labels.size(); ++i)
*         std::puts(labels[i].c_str());
*
*   The example above opens the connection; the face releases every list, row
* set, text and value when it goes.
*
* OPTIONS
* -------
*   The layer's own, passed as they are: its flags, enums and option structs.
* face::runtime_format leaves a format built at run time unchecked, call by
* call.
*
* CONFIGURATION
* -------------
*   cfg_db_face.h's D_CFG_DB_FACE_FORMAT_CHECK, 1 by default, checks a literal
* format against its arguments at compile time, from C++20. cfg_neo4j_common.h's
* D_CFG_NEO4J builds the layer or its stubs; the face is the same either way.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/neo4j/neo4j_face.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FACE
    ----
    1.  Reading values
         1.  DNeo4jValueView
         2.  DNeo4jValue
    2.  Giving values
         1.  internal::neo4j_vector_element
         2.  DNeo4jValueArg
         3.  DNeo4jParameter
         4.  DNeo4jParametersArg
    3.  The cursor
         1.  DNeo4jCursor
              1.  Ownership
              2.  Reading
    4.  The connection
         1.  internal::neo4j_work
         2.  DNeo4j
              1.  Ownership
              2.  Results and values
              3.  Servers and errors
              4.  Connections
              5.  Statements
              6.  Cursors
              7.  Transactions
              8.  Databases
              9.  Labels, types and properties
              10. Constraints and indexes
              11. Settings
              12. Maintenance
    5.  Swapping
2.  COST
    ----
    1.  Sizes and moves
*/

#ifndef DJINTERP_DB_NEO4J_FACE_HPP
#define DJINTERP_DB_NEO4J_FACE_HPP 1

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
// djinterp
#include "../db_face.hpp"         // DStringArg, DText, the lists, the levels
#include "../../c/neo4j/neo4j.h"  // the layer
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t,
                                                          // INT64_MAX


// std, by level: what the forms each level adds take and return
// (db_face.hpp, 1)
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #include <exception>         // std::exception_ptr
    #include <initializer_list>  // std::initializer_list
    #include <type_traits>       // std::is_nothrow_move_constructible
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
#if D_INTERNAL_DB_FACE_OPTIONAL
    #include <optional>  // std::optional
#endif  // D_INTERNAL_DB_FACE_OPTIONAL
#if D_INTERNAL_DB_FACE_SPAN
    #include <span>  // std::span
#endif  // D_INTERNAL_DB_FACE_SPAN
#if D_INTERNAL_DB_FACE_EXPECTED
    #include <expected>     // std::expected, std::unexpected
    #include <string_view>  // std::string_view
#endif  // D_INTERNAL_DB_FACE_EXPECTED

// 64-bit floor: the layer needs a 64-bit integer type, and below it the face
// compiles to nothing, as db_face.hpp does.
#if defined(INT64_MAX)

namespace djinterp
{
namespace db
{
namespace face
{


//==============================================================================
// 1.  FACE
//==============================================================================

// 1.1    Reading values
//------------------------------------------------------------------------------
// 1.1.1
// DNeo4jValueView
//   class: a value the layer lent, to read: a record's, a parameter's, a
// summary's. A pointer, and no more: it lives as long as what it points at,
// which for a record is until its cursor reads again or closes. The functions
// of neo4j_value.h that read a value are its members, the "value_" of their
// names dropped, whose contracts they keep. A view of nothing, as find gives
// for a name that is not there, reads as nothing: each conversion answers
// D_DB_INVALID_ARGUMENT, so a chain of finds needs one check, at its end.
class DNeo4jValueView
{
public:
    D_CONSTEXPR
    DNeo4jValueView() D_NOEXCEPT
        : m_value(D_NULLPTR)
    {}

    // of a value's address, NULL allowed; or of a value, which must outlive the
    // view, as a temporary does for the call it is an argument to
    D_CONSTEXPR
    DNeo4jValueView(
        const struct dj_neo4j_value* _value
    ) D_NOEXCEPT
        : m_value(_value)
    {}

    D_CONSTEXPR
    DNeo4jValueView(
        const struct dj_neo4j_value& _value
    ) D_NOEXCEPT
        : m_value(&_value)
    {}

    // what it is - the value, for the layer's own calls, NULL when there is
    // none; its type, null's when there is none; whether it is Neo4j's null, or
    // none; and its size, as struct dj_neo4j_value counts it
    D_NODISCARD D_CONSTEXPR const struct dj_neo4j_value* core() const D_NOEXCEPT
    {
        return m_value;
    }

    D_NODISCARD D_CONSTEXPR enum dj_neo4j_type type() const D_NOEXCEPT
    {
        return (m_value) ? m_value->type
                         : D_NEO4J_TYPE_NULL;
    }

    D_NODISCARD D_CONSTEXPR bool is_null() const D_NOEXCEPT
    {
        return (type() == D_NEO4J_TYPE_NULL);
    }

    D_NODISCARD D_CONSTEXPR std::size_t size() const D_NOEXCEPT
    {
        return (m_value) ? m_value->size
                         : 0u;
    }

    // inside it - a map's, a node's or a relationship's value by its name, and
    // a list's by its place; a view of nothing where there is none
    D_NODISCARD DNeo4jValueView find(
        DStringArg _key
    ) const D_NOEXCEPT
    {
        return DNeo4jValueView(d_neo4j_value_find(m_value,
                                                  _key.c_str()));
    }

    D_NODISCARD DNeo4jValueView operator[](
        std::size_t _index
    ) const D_NOEXCEPT
    {
        // a list, and one of its items
        if ( (type() != D_NEO4J_TYPE_LIST) ||
             (_index >= m_value->size) )
        {
            return DNeo4jValueView();
        }

        return DNeo4jValueView(&m_value->as.items[_index]);
    }

    D_NODISCARD bool equal(
        DNeo4jValueView _other
    ) const D_NOEXCEPT
    {
        return d_neo4j_value_equal(m_value,
                                   _other.m_value);
    }

    // conversions - each writes the value as one type where it is of it, or
    // converts to it exactly, and says D_DB_MISMATCH where not
    int to_bool(
        bool& _out
    ) const D_NOEXCEPT
    {
        return d_neo4j_value_to_bool(m_value,
                                     &_out);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<bool, int> to_bool() const D_NOEXCEPT
    {
        bool      value{};
        const int result = d_neo4j_value_to_bool(m_value,
                                                 &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int to_int64(
        re_std::int64_t& _out
    ) const D_NOEXCEPT
    {
        return d_neo4j_value_to_int64(m_value,
                                      &_out);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<re_std::int64_t, int> to_int64() const D_NOEXCEPT
    {
        re_std::int64_t value{};
        const int       result = d_neo4j_value_to_int64(m_value,
                                                        &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int to_double(
        double& _out
    ) const D_NOEXCEPT
    {
        return d_neo4j_value_to_double(m_value,
                                       &_out);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<double, int> to_double() const D_NOEXCEPT
    {
        double    value{};
        const int result = d_neo4j_value_to_double(m_value,
                                                   &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    // a text as the layer has it, up to its NUL; and whole, whatever bytes it
    // holds
    int to_text(
        const char*& _out
    ) const D_NOEXCEPT
    {
        return d_neo4j_value_to_text(m_value,
                                     &_out);
    }

    int to_text(
        std::string& _out
    ) const
    {
        const char* text   = D_NULLPTR;
        const int   result = d_neo4j_value_to_text(m_value,
                                                   &text);

        // the text's own size; one of no bytes may have no address
        if ( (result == 0) &&
             (text) )
        {
            _out.assign(text,
                        m_value->size);
        }
        else if (result == 0)
        {
            _out.clear();
        }

        return result;
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<std::string_view, int> to_text() const D_NOEXCEPT
    {
        const char* text   = nullptr;
        const int   result = d_neo4j_value_to_text(m_value,
                                                   &text);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return std::string_view(text,
                                m_value->size);
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    // texts - the value as JSON, and as a column of rows shows it
    int to_json(
        DText& _json
    ) const D_NOEXCEPT
    {
        return d_neo4j_value_to_json(m_value,
                                     _json.out());
    }

    int to_json(
        std::string& _json
    ) const
    {
        DText     text_value;
        const int result = d_neo4j_value_to_json(m_value,
                                                 text_value.out());

        _json = text_value.str();

        return result;
    }

#if D_INTERNAL_DB_FACE_OPTIONAL
    int to_json(
        std::optional<std::string>& _json
    ) const
    {
        DText     text_value;
        const int result = d_neo4j_value_to_json(m_value,
                                                 text_value.out());

        // the text; nothing for null, and for a failure
        if (text_value.is_null())
        {
            _json.reset();
        }
        else
        {
            _json = text_value.str();
        }

        return result;
    }
#endif  // D_INTERNAL_DB_FACE_OPTIONAL

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DText, int> to_json() const D_NOEXCEPT
    {
        DText     value{};
        const int result = d_neo4j_value_to_json(m_value,
                                                 value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int format(
        DText& _text
    ) const D_NOEXCEPT
    {
        return d_neo4j_value_format(m_value,
                                    _text.out());
    }

    int format(
        std::string& _text
    ) const
    {
        DText     text_value;
        const int result = d_neo4j_value_format(m_value,
                                                text_value.out());

        _text = text_value.str();

        return result;
    }

#if D_INTERNAL_DB_FACE_OPTIONAL
    int format(
        std::optional<std::string>& _text
    ) const
    {
        DText     text_value;
        const int result = d_neo4j_value_format(m_value,
                                                text_value.out());

        // the text; nothing for null, and for a failure
        if (text_value.is_null())
        {
            _text.reset();
        }
        else
        {
            _text = text_value.str();
        }

        return result;
    }
#endif  // D_INTERNAL_DB_FACE_OPTIONAL

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DText, int> format() const D_NOEXCEPT
    {
        DText     value{};
        const int result = d_neo4j_value_format(m_value,
                                                value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

private:
    const struct dj_neo4j_value* m_value;
};

// 1.1.2
// DNeo4jValue
//   class: a value of its own, with everything it holds: a copy made by
// d_neo4j_value_copy, released with d_db_free when the object goes. Made empty,
// and filled by copy; read through view(). Not copyable; movable from C++11.
class DNeo4jValue
{
public:
    D_CONSTEXPR
    DNeo4jValue() D_NOEXCEPT
        : m_value(D_NULLPTR)
    {}

    /**
     * @brief Makes an object that owns a value copied elsewhere.
     *
     * @param[in] _owned  the value, as d_neo4j_value_copy made it, or `NULL`
     *                    for none.
     * @post The object releases `_owned` with d_db_free; the caller no longer
     *       does.
     */
    explicit D_CONSTEXPR
    DNeo4jValue(
        struct dj_neo4j_value* _owned
    ) D_NOEXCEPT
        : m_value(_owned)
    {}

    ~DNeo4jValue()
    {
        // a value, when there is one; an empty object calls nothing
        if (m_value)
        {
            d_db_free(m_value);
        }
    }

#if D_MOVE_ENABLED
    // moving - a value passes to the object moved to, which releases what it
    // held; the object moved from holds none
    DNeo4jValue(
        DNeo4jValue&& _other
    ) D_NOEXCEPT
        : m_value(_other.release())
    {}

    DNeo4jValue& operator=(
        DNeo4jValue&& _other
    ) D_NOEXCEPT
    {
        reset(_other.release());

        return *this;
    }
#endif  // D_MOVE_ENABLED

    /**
     * @brief Copies a value, in place of the one held.
     *
     * @param[in] _value  the value, which may be the held one's own, or a part
     *                    of it.
     * @return d_neo4j_value_copy's result.
     * @post On success the object holds the copy, and every view of the one it
     *       held is invalid; on failure it is as it was.
     */
    int copy(
        DNeo4jValueView _value
    ) D_NOEXCEPT
    {
        struct dj_neo4j_value* made   = D_NULLPTR;
        const int              result = d_neo4j_value_copy(_value.core(),
                                                           &made);

        // a failed copy made nothing to keep
        if (result == 0)
        {
            reset(made);
        }

        return result;
    }

    // the value - to read; for the layer's own calls, NULL when there is none;
    // and whether there is one
    D_NODISCARD DNeo4jValueView view() const D_NOEXCEPT
    {
        return DNeo4jValueView(m_value);
    }

    D_NODISCARD const struct dj_neo4j_value* core() const D_NOEXCEPT
    {
        return m_value;
    }

    D_NODISCARD bool is_held() const D_NOEXCEPT
    {
        return (m_value != D_NULLPTR);
    }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    D_EXPLICIT_BOOL
    operator bool() const D_NOEXCEPT
    {
        return is_held();
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Gives up the value without releasing it.
     *
     * @return the value, which the caller then releases with d_db_free; `NULL`
     *         when there is none.
     * @post The object holds none.
     */
    D_NODISCARD struct dj_neo4j_value* release() D_NOEXCEPT
    {
        struct dj_neo4j_value* const held = m_value;

        m_value = D_NULLPTR;

        return held;
    }

    /**
     * @brief Releases the value held, if any, and takes another.
     *
     * @param[in] _owned  the value to own, or `NULL` for none; the one already
     *                    held is kept, not released.
     * @post The value that was held, if another, is released, and every view of
     *       it is invalid.
     */
    void reset(
        struct dj_neo4j_value* _owned = D_NULLPTR
    ) D_NOEXCEPT
    {
        // what is held goes, unless it is what comes
        if (_owned != m_value)
        {
            // a value, when there is one
            if (m_value)
            {
                d_db_free(m_value);
            }

            m_value = _owned;
        }

        return;
    }

    /**
     * @brief Releases the value held, if any, and hands its slot to a layer's
     *        copying to fill.
     *
     * @return where d_neo4j_value_copy writes the copy; the object owns what is
     *         written there.
     * @post The object holds none until the slot is filled.
     */
    struct dj_neo4j_value** out() D_NOEXCEPT
    {
        reset();

        return &m_value;
    }

    // swap - the two objects trade what they hold
    void swap(
        DNeo4jValue& _other
    ) D_NOEXCEPT
    {
        struct dj_neo4j_value* const held = m_value;

        m_value        = _other.m_value;
        _other.m_value = held;

        return;
    }

private:
    D_DELETED_FN_MSG(DNeo4jValue(const DNeo4jValue&),
                     "a value owns its memory; move it, or copy its view")
    D_DELETED_FN_MSG(DNeo4jValue& operator=(const DNeo4jValue&),
                     "a value owns its memory; move it, or copy its view")

    struct dj_neo4j_value* m_value;
};

// 1.2    Giving values
//------------------------------------------------------------------------------
// 1.2.1
// internal::neo4j_vector_element
//   trait: a vector's number type by the C++ type of its numbers; no other type
// has one, so a vector of any other doesn't compile.
namespace internal
{

template<typename Type>
struct neo4j_vector_element;

template<>
struct neo4j_vector_element<re_std::int8_t>
{
    static const enum dj_neo4j_vector_type value = D_NEO4J_VECTOR_INT8;
};

template<>
struct neo4j_vector_element<re_std::int16_t>
{
    static const enum dj_neo4j_vector_type value = D_NEO4J_VECTOR_INT16;
};

template<>
struct neo4j_vector_element<re_std::int32_t>
{
    static const enum dj_neo4j_vector_type value = D_NEO4J_VECTOR_INT32;
};

template<>
struct neo4j_vector_element<re_std::int64_t>
{
    static const enum dj_neo4j_vector_type value = D_NEO4J_VECTOR_INT64;
};

template<>
struct neo4j_vector_element<float>
{
    static const enum dj_neo4j_vector_type value = D_NEO4J_VECTOR_FLOAT32;
};

template<>
struct neo4j_vector_element<double>
{
    static const enum dj_neo4j_vector_type value = D_NEO4J_VECTOR_FLOAT64;
};

}  // namespace internal

// forward declarations
class DNeo4jParametersArg;

// 1.2.2
// DNeo4jValueArg
//   class: a value given to a statement, made from a C++ one: the layer's
// struct dj_neo4j_value, and no more. It borrows as DStringArg does: a text's
// or an array's bytes stay the caller's, and must live until the call returns,
// as a temporary's do for the call it is an argument to. A bool, an integer
// that fits Neo4j's signed 64 bits, a double and a text each make their own
// type; a NULL text, and an argument made empty, null. The layer's own makers
// give every other type (d_neo4j_value_date and the rest of neo4j_value.h, 2),
// and what a view reads can be given back. What has no one meaning is refused:
// a pointer, a character, a wider unsigned integer, a long double.
class DNeo4jValueArg : public dj_neo4j_value
{
public:
    DNeo4jValueArg() D_NOEXCEPT
        : dj_neo4j_value(d_neo4j_value_null())
    {}

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    DNeo4jValueArg(
        std::nullptr_t _null
    ) D_NOEXCEPT
        : dj_neo4j_value(d_neo4j_value_null())
    {
        (void)_null;
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    DNeo4jValueArg(
        bool _value
    ) D_NOEXCEPT
        : dj_neo4j_value(d_neo4j_value_boolean(_value))
    {}

    // integers - every type whose values all fit
    DNeo4jValueArg(
        signed char _value
    ) D_NOEXCEPT
        : dj_neo4j_value(d_neo4j_value_integer(_value))
    {}

    DNeo4jValueArg(
        unsigned char _value
    ) D_NOEXCEPT
        : dj_neo4j_value(d_neo4j_value_integer(_value))
    {}

    DNeo4jValueArg(
        short _value
    ) D_NOEXCEPT
        : dj_neo4j_value(d_neo4j_value_integer(_value))
    {}

    DNeo4jValueArg(
        unsigned short _value
    ) D_NOEXCEPT
        : dj_neo4j_value(d_neo4j_value_integer(_value))
    {}

    DNeo4jValueArg(
        int _value
    ) D_NOEXCEPT
        : dj_neo4j_value(d_neo4j_value_integer(_value))
    {}

    DNeo4jValueArg(
        unsigned int _value
    ) D_NOEXCEPT
        : dj_neo4j_value(d_neo4j_value_integer(_value))
    {}

    DNeo4jValueArg(
        long _value
    ) D_NOEXCEPT
        : dj_neo4j_value(d_neo4j_value_integer(_value))
    {}

#if D_ENV_HAS_LONG_LONG
D_LONG_LONG_DIAG_PUSH
    DNeo4jValueArg(
        long long _value
    ) D_NOEXCEPT
        : dj_neo4j_value(d_neo4j_value_integer(_value))
    {}

D_LONG_LONG_DIAG_POP
#endif  // D_ENV_HAS_LONG_LONG

    DNeo4jValueArg(
        float _value
    ) D_NOEXCEPT
        : dj_neo4j_value(d_neo4j_value_float(_value))
    {}

    DNeo4jValueArg(
        double _value
    ) D_NOEXCEPT
        : dj_neo4j_value(d_neo4j_value_float(_value))
    {}

    // texts - a C string up to its NUL, and a std::string whole
    DNeo4jValueArg(
        const char* _text
    ) D_NOEXCEPT
        : dj_neo4j_value(d_neo4j_value_string(_text))
    {}

    DNeo4jValueArg(
        char* _text
    ) D_NOEXCEPT
        : dj_neo4j_value(d_neo4j_value_string(_text))
    {}

    DNeo4jValueArg(
        const std::string& _text
    ) D_NOEXCEPT
        : dj_neo4j_value(d_neo4j_value_string_of(_text.data(),
                                                 _text.size()))
    {}

    // the layer's values - one its makers made, or a record's; what a view
    // sees, nothing being null; and an owned one
    DNeo4jValueArg(
        const struct dj_neo4j_value& _value
    ) D_NOEXCEPT
        : dj_neo4j_value(_value)
    {}

    DNeo4jValueArg(
        DNeo4jValueView _value
    ) D_NOEXCEPT
        : dj_neo4j_value( (_value.core()) ? *_value.core()
                                          : d_neo4j_value_null() )
    {}

    DNeo4jValueArg(
        const DNeo4jValue& _value
    ) D_NOEXCEPT
        : dj_neo4j_value( (_value.core()) ? *_value.core()
                                          : d_neo4j_value_null() )
    {}

    // list_of - a list, of any mix of types, from an array; from C++11 from
    // values in braces, for the call they are written in; from C++20 a span
    template<std::size_t Count>
    static DNeo4jValueArg list_of(
        const DNeo4jValueArg (&_items)[Count]
    ) D_NOEXCEPT
    {
        return m_list(_items,
                      Count);
    }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    static DNeo4jValueArg list_of(
        std::initializer_list<DNeo4jValueArg> _items
    ) noexcept
    {
        return m_list(_items.begin(),
                      _items.size());
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#if D_INTERNAL_DB_FACE_SPAN
    static DNeo4jValueArg list_of(
        std::span<const DNeo4jValueArg> _items
    ) noexcept
    {
        return m_list(_items.data(),
                      _items.size());
    }
#endif  // D_INTERNAL_DB_FACE_SPAN

    // map_of - a map, from whatever a statement's parameters are given as
    static DNeo4jValueArg map_of(
        const DNeo4jParametersArg& _entries
    ) D_NOEXCEPT;

    // vector_of - a vector, which Neo4j 2025.10 and later takes (Bolt 6), its
    // number type read from the numbers' own: 8 to 64 bits signed, float or
    // double; from an address and a count, an array, or, from C++20, a span
    template<typename Type>
    static DNeo4jValueArg vector_of(
        const Type* _numbers,
        std::size_t _count
    ) D_NOEXCEPT
    {
        return DNeo4jValueArg(
            d_neo4j_value_vector(internal::neo4j_vector_element<Type>::value,
                                 _numbers,
                                 _count));
    }

    template<typename    Type,
             std::size_t Count>
    static DNeo4jValueArg vector_of(
        const Type (&_numbers)[Count]
    ) D_NOEXCEPT
    {
        return vector_of(&_numbers[0],
                         Count);
    }

#if D_INTERNAL_DB_FACE_SPAN
    template<typename Type>
    static DNeo4jValueArg vector_of(
        std::span<const Type> _numbers
    ) noexcept
    {
        return vector_of(_numbers.data(),
                         _numbers.size());
    }
#endif  // D_INTERNAL_DB_FACE_SPAN

private:
    template<typename Type>
    D_DELETED_FN_MSG(DNeo4jValueArg(const Type&),
                     "a value takes a bool, an integer that fits 64 signed "
                     "bits, a double or a text; convert anything else")

    // m_list - a list of _count arguments, each a value of the layer's and no
    // more (2.1), so that they stand as an array of those
    static DNeo4jValueArg m_list(
        const DNeo4jValueArg* _items,
        std::size_t           _count
    ) D_NOEXCEPT
    {
        const struct dj_neo4j_value* const items = _items;

        return DNeo4jValueArg(d_neo4j_value_list(items,
                                                 _count));
    }
};

// 1.2.3
// DNeo4jParameter
//   class: a statement's parameter, or a map's entry: a name and a value, the
// layer's struct dj_neo4j_entry, and no more. It borrows both, as
// DNeo4jValueArg does.
class DNeo4jParameter : public dj_neo4j_entry
{
public:
    DNeo4jParameter(
        DStringArg            _name,
        const DNeo4jValueArg& _value
    ) D_NOEXCEPT
        : dj_neo4j_entry(m_entry(_name.c_str(),
                                 _value))
    {}

private:
    // m_entry - the two as the layer's struct
    static struct dj_neo4j_entry m_entry(
        const char*                  _name,
        const struct dj_neo4j_value& _value
    ) D_NOEXCEPT
    {
        const struct dj_neo4j_entry entry = { _name, _value };

        return entry;
    }
};

// 1.2.4
// DNeo4jParametersArg
//   class: a statement's parameters, as an argument: none, an array, a
// std::vector, from C++11 parameters in braces, from C++20 a std::span. An
// address and a count, and no more: it borrows the parameters, and those
// written in braces live only as long as the call they are written in, so it is
// made there, never kept.
class DNeo4jParametersArg
{
public:
    D_CONSTEXPR
    DNeo4jParametersArg() D_NOEXCEPT
        : m_entries(D_NULLPTR),
          m_count(0u)
    {}

    D_CONSTEXPR
    DNeo4jParametersArg(
        const struct dj_neo4j_entry* _entries,
        std::size_t                  _count
    ) D_NOEXCEPT
        : m_entries(_entries),
          m_count(_count)
    {}

    template<std::size_t Count>
    D_CONSTEXPR
    DNeo4jParametersArg(
        const struct dj_neo4j_entry (&_entries)[Count]
    ) D_NOEXCEPT
        : m_entries(&_entries[0]),
          m_count(Count)
    {}

    template<std::size_t Count>
    D_CONSTEXPR
    DNeo4jParametersArg(
        const DNeo4jParameter (&_parameters)[Count]
    ) D_NOEXCEPT
        : m_entries(&_parameters[0]),
          m_count(Count)
    {}

    DNeo4jParametersArg(
        const std::vector<DNeo4jParameter>& _parameters
    ) D_NOEXCEPT
        : m_entries((_parameters.empty()) ? D_NULLPTR
                                          : &_parameters[0]),
          m_count(_parameters.size())
    {}

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    DNeo4jParametersArg(
        std::initializer_list<DNeo4jParameter> _parameters
    ) noexcept
        : m_entries(nullptr),
          m_count(_parameters.size())
    {
        // set here, since a constructor's list would have GCC warn that a
        // variable of this type outlives what the braces hold, as it would
        m_entries = _parameters.begin();
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#if D_INTERNAL_DB_FACE_SPAN
    DNeo4jParametersArg(
        std::span<const DNeo4jParameter> _parameters
    ) noexcept
        : m_entries(_parameters.data()),
          m_count(_parameters.size())
    {}
#endif  // D_INTERNAL_DB_FACE_SPAN

    // the parameters, as the layer takes them
    D_NODISCARD D_CONSTEXPR const struct dj_neo4j_entry* entries() const D_NOEXCEPT
    {
        return m_entries;
    }

    D_NODISCARD D_CONSTEXPR std::size_t count() const D_NOEXCEPT
    {
        return m_count;
    }

private:
    const struct dj_neo4j_entry* m_entries;
    std::size_t                  m_count;
};

/*
DNeo4jValueArg::map_of
  Here, since it needs the parameters' type whole.
*/
inline
DNeo4jValueArg
DNeo4jValueArg::map_of(
    const DNeo4jParametersArg& _entries
) D_NOEXCEPT
{
    return DNeo4jValueArg(d_neo4j_value_map(_entries.entries(),
                                            _entries.count()));
}

// 1.3    The cursor
//------------------------------------------------------------------------------
// 1.3.1
// DNeo4jCursor
//   class: a cursor over a statement's records - the layer's struct
// dj_neo4j_cursor - owned: closed when the object goes, which lets go the
// records not read. Made empty, and filled by face::DNeo4j's query_cursor;
// every function of neo4j_cursor.h that takes a cursor is a member, the
// "cursor_" of its name dropped, whose contract it keeps. Not copyable; movable
// from C++11.
class DNeo4jCursor
{
public:
    // 1.3.1.1
    // Ownership
    //   a cursor made empty holds none; whatever a cursor holds, it closes when
    // it goes.
    D_CONSTEXPR
    DNeo4jCursor() D_NOEXCEPT
        : m_cursor(D_NULLPTR)
    {}

    /**
     * @brief Makes a cursor that owns one opened elsewhere.
     *
     * @param[in] _owned  the cursor, or `NULL` for none.
     * @post The object closes `_owned`; the caller no longer does.
     */
    explicit D_CONSTEXPR
    DNeo4jCursor(
        struct dj_neo4j_cursor* _owned
    ) D_NOEXCEPT
        : m_cursor(_owned)
    {}

    ~DNeo4jCursor()
    {
        // a cursor, when there is one; an empty object calls nothing
        if (m_cursor)
        {
            (void)d_neo4j_cursor_close(m_cursor);
        }
    }

#if D_MOVE_ENABLED
    // moving - a cursor passes to the object moved to, which releases what it
    // held; the object moved from holds none
    DNeo4jCursor(
        DNeo4jCursor&& _other
    ) D_NOEXCEPT
        : m_cursor(_other.release())
    {}

    DNeo4jCursor& operator=(
        DNeo4jCursor&& _other
    ) D_NOEXCEPT
    {
        reset(_other.release());

        return *this;
    }
#endif  // D_MOVE_ENABLED

    // the handle - the cursor, for the layer's own calls, NULL when there is
    // none; and whether there is one
    D_NODISCARD struct dj_neo4j_cursor* handle() const D_NOEXCEPT
    {
        return m_cursor;
    }

    D_NODISCARD bool is_open() const D_NOEXCEPT
    {
        return (m_cursor != D_NULLPTR);
    }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    D_EXPLICIT_BOOL
    operator bool() const D_NOEXCEPT
    {
        return is_open();
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Gives up the cursor without closing it.
     *
     * @return the cursor, which the caller then closes with
     *         d_neo4j_cursor_close; `NULL` when there is none.
     * @post The object holds no cursor.
     */
    D_NODISCARD struct dj_neo4j_cursor* release() D_NOEXCEPT
    {
        struct dj_neo4j_cursor* const held = m_cursor;

        m_cursor = D_NULLPTR;

        return held;
    }

    /**
     * @brief Closes the cursor held, if any, and takes another.
     *
     * @param[in] _owned  the cursor to own, or `NULL` for none; the one already
     *                    held is kept, not closed.
     * @post The cursor that was held, if another, is closed.
     */
    void reset(
        struct dj_neo4j_cursor* _owned = D_NULLPTR
    ) D_NOEXCEPT
    {
        // what is held goes, unless it is what comes
        if (_owned != m_cursor)
        {
            // a cursor, when there is one
            if (m_cursor)
            {
                (void)d_neo4j_cursor_close(m_cursor);
            }

            m_cursor = _owned;
        }

        return;
    }

    /**
     * @brief Closes the cursor, as d_neo4j_cursor_close does.
     *
     * @return whether the statement went well: 0, or its failure; 0 when there
     *         is no cursor.
     * @post The object holds no cursor.
     */
    int close() D_NOEXCEPT
    {
        return d_neo4j_cursor_close(release());
    }

    /**
     * @brief Closes the cursor held, if any, and hands its slot to the layer's
     *        opening to fill.
     *
     * @return where the layer writes the cursor it opens; the object owns what
     *         is written there.
     * @post The object holds no cursor until the opening fills the slot, and
     *       holds none when the opening fails.
     */
    struct dj_neo4j_cursor** out() D_NOEXCEPT
    {
        reset();

        return &m_cursor;
    }

    // swap - the two objects trade what they hold
    void swap(
        DNeo4jCursor& _other
    ) D_NOEXCEPT
    {
        struct dj_neo4j_cursor* const held = m_cursor;

        m_cursor        = _other.m_cursor;
        _other.m_cursor = held;

        return;
    }

    // 1.3.1.2
    // Reading
    //   neo4j_cursor.h's functions that take a cursor. next gives a record as
    // the layer has it, an array of as many values as there are columns, NULL
    // once they are done.
    D_NODISCARD std::size_t column_count() const D_NOEXCEPT
    {
        return d_neo4j_cursor_column_count(m_cursor);
    }

    D_NODISCARD const char* column_name(
        std::size_t _column
    ) const D_NOEXCEPT
    {
        return d_neo4j_cursor_column_name(m_cursor,
                                          _column);
    }

    int next(
        const struct dj_neo4j_value*& _record
    ) D_NOEXCEPT
    {
        return d_neo4j_cursor_next(m_cursor,
                                   &_record);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<const struct dj_neo4j_value*, int> next() D_NOEXCEPT
    {
        const struct dj_neo4j_value* value  = nullptr;
        const int                    result = d_neo4j_cursor_next(m_cursor,
                                                                  &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int fetch(
        std::size_t _max,
        DRows&      _rows
    ) D_NOEXCEPT
    {
        return d_neo4j_cursor_fetch(m_cursor,
                                    _max,
                                    _rows.out());
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DRows, int> fetch(
        std::size_t _max
    ) D_NOEXCEPT
    {
        DRows     value{};
        const int result = d_neo4j_cursor_fetch(m_cursor,
                                                _max,
                                                value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    D_NODISCARD bool is_done() const D_NOEXCEPT
    {
        return d_neo4j_cursor_is_done(m_cursor);
    }

private:
    D_DELETED_FN_MSG(DNeo4jCursor(const DNeo4jCursor&),
                     "a cursor owns what the server began; move it")
    D_DELETED_FN_MSG(DNeo4jCursor& operator=(const DNeo4jCursor&),
                     "a cursor owns what the server began; move it")

    struct dj_neo4j_cursor* m_cursor;
};

// 1.4    The connection
//------------------------------------------------------------------------------
// 1.4.1
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
// internal::neo4j_work
//   struct template: what transact hands the layer to run any callable as a
// transaction's work: the face, the callable, and what it threw, which waits
// here until the layer, which is C, has returned.
namespace internal
{

template<typename Database,
         typename Work>
struct neo4j_work
{
    Database*          face;
    Work*              work;
    std::exception_ptr thrown;

    // run - the layer's work: the callable's result, or, where it threw, one
    // that has the transaction rolled back and not tried again
    static int run(
        struct dj_neo4j* _db,
        void*            _user
    ) noexcept
    {
        neo4j_work* const self   = static_cast<neo4j_work*>(_user);
        int               result = D_DB_INVALID_ARGUMENT;

        // the face's own handle, which the callable reaches through it
        (void)_db;
        self->thrown = nullptr;

        D_TRY
        {
            result = (*self->work)(*self->face);
        }
        D_CATCH_ALL
        {
            self->thrown = std::current_exception();
        }

        return result;
    }
};

}  // namespace internal
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

// 1.4.2
// DNeo4j
//   class: a Neo4j handle, owned: closed when the object goes. Every member
// forwards to the layer's function of the same name, whose contract it keeps.
// Not copyable; movable from C++11.
class DNeo4j
{
public:
    // transaction_mode
    //   type: how a transaction begins, for face::DTransaction: its options, as
    // d_neo4j_begin_with reads them, or `NULL` for one that may write.
    typedef const dj_neo4j_transaction_options* transaction_mode;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    // format
    //   type: an f form's format, for the arguments that follow it: a literal
    // in Cypher's dialect, read at compile time from C++20, or a format
    // runtime_format marked (db_face.hpp, 2.3).
    template<typename... Args>
    using format = DFormatArg<internal::cypher_dialect, Args...>;
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    // 1.4.2.1
    // Ownership
    //   a face made empty holds no handle; whatever a face holds, it closes
    // when it goes.
    D_CONSTEXPR
    DNeo4j() D_NOEXCEPT
        : m_db(D_NULLPTR)
    {}

    /**
     * @brief Makes a face that owns a handle made elsewhere, by the layer's own
     *        calls, say.
     *
     * @param[in] _owned  the handle, or `NULL` for none.
     * @post The face closes `_owned`; the caller no longer does.
     */
    explicit D_CONSTEXPR
    DNeo4j(
        struct dj_neo4j* _owned
    ) D_NOEXCEPT
        : m_db(_owned)
    {}

    ~DNeo4j()
    {
        // a handle, when there is one; an empty object calls nothing
        if (m_db)
        {
            (void)d_neo4j_close(m_db);
        }
    }

#if D_MOVE_ENABLED
    // moving - a handle passes to the object moved to, which releases what it
    // held; the object moved from holds none
    DNeo4j(
        DNeo4j&& _other
    ) D_NOEXCEPT
        : m_db(_other.release())
    {}

    DNeo4j& operator=(
        DNeo4j&& _other
    ) D_NOEXCEPT
    {
        reset(_other.release());

        return *this;
    }
#endif  // D_MOVE_ENABLED

    // the handle - the layer's, for its own calls, NULL when there is none; and
    // whether its connection stands, as the last call that used it left it,
    // which is false without a handle
    D_NODISCARD struct dj_neo4j* handle() const D_NOEXCEPT
    {
        return m_db;
    }

    D_NODISCARD bool is_open() const D_NOEXCEPT
    {
        return d_neo4j_is_open(m_db);
    }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    D_EXPLICIT_BOOL
    operator bool() const D_NOEXCEPT
    {
        return is_open();
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Gives up the handle without closing it.
     *
     * @return the handle, which the caller then closes with d_neo4j_close;
     *         `NULL` when there is none.
     * @post The face holds no handle.
     */
    D_NODISCARD struct dj_neo4j* release() D_NOEXCEPT
    {
        struct dj_neo4j* const held = m_db;

        m_db = D_NULLPTR;

        return held;
    }

    /**
     * @brief Closes the handle held, if any, and takes another.
     *
     * @param[in] _owned  the handle to own, or `NULL` for none; the one already
     *                    held is kept, not closed.
     * @post The handle that was held, if another, is closed, and the cursors
     *       opened through it are done.
     */
    void reset(
        struct dj_neo4j* _owned = D_NULLPTR
    ) D_NOEXCEPT
    {
        // what is held goes, unless it is what comes
        if (_owned != m_db)
        {
            // a handle, when there is one
            if (m_db)
            {
                (void)d_neo4j_close(m_db);
            }

            m_db = _owned;
        }

        return;
    }

    // swap - the two objects trade what they hold
    void swap(
        DNeo4j& _other
    ) D_NOEXCEPT
    {
        struct dj_neo4j* const held = m_db;

        m_db        = _other.m_db;
        _other.m_db = held;

        return;
    }

    // default_transaction_mode - how face::DTransaction begins when told
    // nothing: a transaction that may write
    D_NODISCARD static D_CONSTEXPR transaction_mode default_transaction_mode() D_NOEXCEPT
    {
        return D_NULLPTR;
    }

    // 1.4.2.2
    // Results and values
    //   neo4j_common.h's results and their kinds, neo4j_query.h's quoting, and
    // neo4j_value.h's names and calendar: static, since they need no handle.
    D_NODISCARD static bool result_is_server(
        int _result
    ) D_NOEXCEPT
    {
        return d_neo4j_result_is_server(_result);
    }

    D_NODISCARD static bool result_is_connection(
        int _result
    ) D_NOEXCEPT
    {
        return d_neo4j_result_is_connection(_result);
    }

    D_NODISCARD static bool result_is_transient(
        int _result
    ) D_NOEXCEPT
    {
        return d_neo4j_result_is_transient(_result);
    }

    D_NODISCARD static const char* result_name(
        int _result
    ) D_NOEXCEPT
    {
        return d_neo4j_result_name(_result);
    }

    D_NODISCARD static int result_from_name(
        DStringArg _name
    ) D_NOEXCEPT
    {
        return d_neo4j_result_from_name(_name.c_str());
    }

    D_NODISCARD static const char* result_message(
        int _result
    ) D_NOEXCEPT
    {
        return d_neo4j_result_message(_result);
    }

    D_NODISCARD static enum dj_db_vendor_kind kind(
        re_std::int32_t _result
    ) D_NOEXCEPT
    {
        return d_neo4j_kind(_result);
    }

    static void kind_set(
        dj_db_kind_fn _fn,
        void*         _user
    ) D_NOEXCEPT
    {
        d_neo4j_kind_set(_fn,
                         _user);

        return;
    }

    D_NODISCARD static enum dj_db_vendor_kind kind_default(
        re_std::int32_t _result,
        DStringArg      _sqlstate,
        void*           _user
    ) D_NOEXCEPT
    {
        return d_neo4j_kind_default(_result,
                                    _sqlstate.c_str(),
                                    _user);
    }

    static void quote_identifier(
        DStringArg _name,
        DText&     _quoted
    ) D_NOEXCEPT
    {
        _quoted.reset(d_neo4j_quote_identifier(_name.c_str()));

        return;
    }

    D_NODISCARD static std::string quote_identifier(
        DStringArg _name
    )
    {
        const DText quoted(d_neo4j_quote_identifier(_name.c_str()));

        return quoted.str();
    }

    static void quote_literal(
        DStringArg _text,
        DText&     _quoted
    ) D_NOEXCEPT
    {
        _quoted.reset(d_neo4j_quote_literal(_text.c_str()));

        return;
    }

    D_NODISCARD static std::string quote_literal(
        DStringArg _text
    )
    {
        const DText quoted(d_neo4j_quote_literal(_text.c_str()));

        return quoted.str();
    }

    // the name of a value's type; status_message and face::type_name are
    // db_common.h's
    D_NODISCARD static const char* type_name(
        enum dj_neo4j_type _type
    ) D_NOEXCEPT
    {
        return d_neo4j_type_name(_type);
    }

    D_NODISCARD static std::size_t vector_type_size(
        enum dj_neo4j_vector_type _type
    ) D_NOEXCEPT
    {
        return d_neo4j_vector_type_size(_type);
    }

    D_NODISCARD static re_std::int64_t days_from_date(
        re_std::int64_t _year,
        int             _month,
        int             _day
    ) D_NOEXCEPT
    {
        return d_neo4j_days_from_date(_year,
                                      _month,
                                      _day);
    }

    static void date_from_days(
        re_std::int64_t  _days,
        re_std::int64_t& _year,
        int&             _month,
        int&             _day
    ) D_NOEXCEPT
    {
        d_neo4j_date_from_days(_days,
                               &_year,
                               &_month,
                               &_day);

        return;
    }

    // 1.4.2.3
    // Servers and errors
    //   neo4j_common.h's server, what it can do, and the handle's latest
    // failure.
    D_NODISCARD const char* server_agent() const D_NOEXCEPT
    {
        return d_neo4j_server_agent(m_db);
    }

    D_NODISCARD const char* server_version() const D_NOEXCEPT
    {
        return d_neo4j_server_version(m_db);
    }

    D_NODISCARD unsigned long server_version_number() const D_NOEXCEPT
    {
        return d_neo4j_server_version_number(m_db);
    }

    D_NODISCARD bool server_at_least(
        unsigned _major,
        unsigned _minor,
        unsigned _patch
    ) const D_NOEXCEPT
    {
        return d_neo4j_server_at_least(m_db,
                                       _major,
                                       _minor,
                                       _patch);
    }

    D_NODISCARD unsigned bolt_version() const D_NOEXCEPT
    {
        return d_neo4j_bolt_version(m_db);
    }

    D_NODISCARD const char* connection_id() const D_NOEXCEPT
    {
        return d_neo4j_connection_id(m_db);
    }

    D_NODISCARD bool supports(
        enum dj_neo4j_feature _feature
    ) const D_NOEXCEPT
    {
        return d_neo4j_supports(m_db,
                                _feature);
    }

    D_NODISCARD int error_code() const D_NOEXCEPT
    {
        return d_neo4j_error_code(m_db);
    }

    D_NODISCARD const char* error_message() const D_NOEXCEPT
    {
        return d_neo4j_error_message(m_db);
    }

    D_NODISCARD const char* error_name() const D_NOEXCEPT
    {
        return d_neo4j_error_name(m_db);
    }

    D_NODISCARD const char* error_gql_status() const D_NOEXCEPT
    {
        return d_neo4j_error_gql_status(m_db);
    }

    // 1.4.2.4
    // Connections
    //   neo4j_connection.h.

    /**
     * @brief Connects, as d_neo4j_connect does, in place of the handle held.
     *
     * @param[in] _options  where and as whom; `NULL` connects to localhost with
     *                      every field defaulted.
     * @return d_neo4j_connect's result.
     * @post On success the face holds the new handle, and the one it held is
     *       closed; on failure the face is as it was.
     */
    int connect(
        const struct dj_neo4j_options* _options
    ) D_NOEXCEPT
    {
        struct dj_neo4j* made   = D_NULLPTR;
        const int        result = d_neo4j_connect(_options,
                                                  &made);

        return m_take(result,
                      made);
    }

    /**
     * @brief Connects to the server a text names, as d_neo4j_connect_uri does,
     *        in place of the handle held.
     *
     * @param[in] _uri  the text: bolt:// or neo4j://, each with +s or +ssc.
     * @return d_neo4j_connect_uri's result.
     * @post As for connect.
     */
    int connect_uri(
        DStringArg _uri
    ) D_NOEXCEPT
    {
        struct dj_neo4j* made   = D_NULLPTR;
        const int        result = d_neo4j_connect_uri(_uri.c_str(),
                                                      &made);

        return m_take(result,
                      made);
    }

    /**
     * @brief Connects with settings, as d_neo4j_connect_with does, in place of
     *        the handle held.
     *
     * @param[in] _options   where and as whom; `NULL` connects to localhost
     *                       with every field defaulted.
     * @param[in] _settings  the settings; may be `NULL` when `_count` is 0.
     * @param[in] _count     how many there are.
     * @return d_neo4j_connect_with's result.
     * @post As for connect.
     */
    int connect_with(
        const struct dj_neo4j_options* _options,
        const struct dj_neo4j_setting* _settings,
        std::size_t                    _count
    ) D_NOEXCEPT
    {
        struct dj_neo4j* made   = D_NULLPTR;
        const int        result = d_neo4j_connect_with(_options,
                                                       _settings,
                                                       _count,
                                                       &made,
                                                       D_NULLPTR);

        return m_take(result,
                      made);
    }

    /**
     * @brief Connects as connect_with does, and says why it failed.
     *
     * @param[in]  _options   where and as whom; `NULL` connects to localhost
     *                        with every field defaulted.
     * @param[in]  _settings  the settings; may be `NULL` when `_count` is 0.
     * @param[in]  _count     how many there are.
     * @param[out] _message   the reason when no connection is made, in the
     *                        words of whoever refused it; null otherwise.
     * @return d_neo4j_connect_with's result.
     * @post As for connect.
     */
    int connect_with(
        const struct dj_neo4j_options* _options,
        const struct dj_neo4j_setting* _settings,
        std::size_t                    _count,
        DText&                         _message
    ) D_NOEXCEPT
    {
        struct dj_neo4j* made   = D_NULLPTR;
        const int        result = d_neo4j_connect_with(_options,
                                                       _settings,
                                                       _count,
                                                       &made,
                                                       _message.out());

        return m_take(result,
                      made);
    }

    // connect_with - the settings as an array, its size the count; from C++20
    // as a std::span; each with the reason too
    template<std::size_t Count>
    int connect_with(
        const struct dj_neo4j_options* _options,
        const struct dj_neo4j_setting  (&_settings)[Count]
    ) D_NOEXCEPT
    {
        return connect_with(_options,
                            &_settings[0],
                            Count);
    }

    template<std::size_t Count>
    int connect_with(
        const struct dj_neo4j_options* _options,
        const struct dj_neo4j_setting  (&_settings)[Count],
        DText&                         _message
    ) D_NOEXCEPT
    {
        return connect_with(_options,
                            &_settings[0],
                            Count,
                            _message);
    }

#if D_INTERNAL_DB_FACE_SPAN
    int connect_with(
        const struct dj_neo4j_options*           _options,
        std::span<const struct dj_neo4j_setting> _settings
    ) noexcept
    {
        return connect_with(_options,
                            _settings.data(),
                            _settings.size());
    }

    int connect_with(
        const struct dj_neo4j_options*           _options,
        std::span<const struct dj_neo4j_setting> _settings,
        DText&                                   _message
    ) noexcept
    {
        return connect_with(_options,
                            _settings.data(),
                            _settings.size(),
                            _message);
    }
#endif  // D_INTERNAL_DB_FACE_SPAN

    /**
     * @brief Opens a session over a connection the program made, as
     *        d_neo4j_adopt does, in place of the handle held.
     *
     * @param[in]  _transport  the connection, open and blocking.
     * @param[in]  _owned      whether the handle closes it as well.
     * @param[in]  _options    as whom, and the database; may be `NULL`.
     * @param[in]  _settings   the settings; may be `NULL` when `_count` is 0.
     * @param[in]  _count      how many there are.
     * @param[out] _message    the reason when no session is opened; null
     *                         otherwise.
     * @return d_neo4j_adopt's result.
     * @pre `_transport` outlives the handle.
     * @post As for connect; on failure `_transport` is the caller's still.
     */
    int adopt(
        struct dj_net_connection*      _transport,
        bool                           _owned,
        const struct dj_neo4j_options* _options,
        const struct dj_neo4j_setting* _settings,
        std::size_t                    _count,
        DText&                         _message
    ) D_NOEXCEPT
    {
        struct dj_neo4j* made   = D_NULLPTR;
        const int        result = d_neo4j_adopt(_transport,
                                                _owned,
                                                _options,
                                                _settings,
                                                _count,
                                                &made,
                                                _message.out());

        return m_take(result,
                      made);
    }

    int reconnect() D_NOEXCEPT
    {
        return d_neo4j_reconnect(m_db);
    }

    /**
     * @brief Closes the handle, as d_neo4j_close does.
     *
     * @return 0.
     * @post The face holds no handle.
     */
    int close() D_NOEXCEPT
    {
        return d_neo4j_close(release());
    }

    int ping() D_NOEXCEPT
    {
        return d_neo4j_ping(m_db);
    }

    int use(
        DStringArg _database
    ) D_NOEXCEPT
    {
        return d_neo4j_use(m_db,
                           _database.c_str());
    }

    D_NODISCARD const char* database() const D_NOEXCEPT
    {
        return d_neo4j_database(m_db);
    }

    D_NODISCARD const char* bookmark() const D_NOEXCEPT
    {
        return d_neo4j_bookmark(m_db);
    }

    // set_bookmarks - as an address and a count; as an array; from C++11 in
    // braces; from C++20 as a span
    int set_bookmarks(
        const char* const* _bookmarks,
        std::size_t        _count
    ) D_NOEXCEPT
    {
        return d_neo4j_set_bookmarks(m_db,
                                     _bookmarks,
                                     _count);
    }

    template<std::size_t Count>
    int set_bookmarks(
        const char* const (&_bookmarks)[Count]
    ) D_NOEXCEPT
    {
        return set_bookmarks(&_bookmarks[0],
                             Count);
    }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    int set_bookmarks(
        std::initializer_list<const char*> _bookmarks
    ) noexcept
    {
        return set_bookmarks(_bookmarks.begin(),
                             _bookmarks.size());
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#if D_INTERNAL_DB_FACE_SPAN
    int set_bookmarks(
        std::span<const char* const> _bookmarks
    ) noexcept
    {
        return set_bookmarks(_bookmarks.data(),
                             _bookmarks.size());
    }
#endif  // D_INTERNAL_DB_FACE_SPAN

    // 1.4.2.5
    // Statements
    //   neo4j_query.h. The f forms are there from C++11, their formats checked
    // from C++20 (db_face.hpp, 2.2 to 2.5); the _params ones take parameters as
    // an address and a count, or as a DNeo4jParametersArg does.
    int exec(
        DStringArg _cypher
    ) D_NOEXCEPT
    {
        return d_neo4j_exec(m_db,
                            _cypher.c_str());
    }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    template<typename... Args>
    int execf(
        format<Args...> _format,
        Args...         _args
    ) D_NOEXCEPT
    {
        internal::check_varargs<Args...>();

        return d_neo4j_execf(m_db,
                             _format.c_str(),
                             _args...);
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    int exec_params(
        DStringArg                   _cypher,
        const struct dj_neo4j_entry* _parameters,
        std::size_t                  _count
    ) D_NOEXCEPT
    {
        return d_neo4j_exec_params(m_db,
                                   _cypher.c_str(),
                                   _parameters,
                                   _count);
    }

    int exec_params(
        DStringArg                 _cypher,
        const DNeo4jParametersArg& _parameters
    ) D_NOEXCEPT
    {
        return d_neo4j_exec_params(m_db,
                                   _cypher.c_str(),
                                   _parameters.entries(),
                                   _parameters.count());
    }

    int query_int64(
        re_std::int64_t& _value,
        DStringArg       _cypher
    ) D_NOEXCEPT
    {
        return d_neo4j_query_int64(m_db,
                                   &_value,
                                   _cypher.c_str());
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<re_std::int64_t, int> query_int64(
        DStringArg _cypher
    ) D_NOEXCEPT
    {
        re_std::int64_t value{};
        const int       result = d_neo4j_query_int64(m_db,
                                                     &value,
                                                     _cypher.c_str());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    template<typename... Args>
    int query_int64f(
        re_std::int64_t& _value,
        format<Args...>  _format,
        Args...          _args
    ) D_NOEXCEPT
    {
        internal::check_varargs<Args...>();

        return d_neo4j_query_int64f(m_db,
                                    &_value,
                                    _format.c_str(),
                                    _args...);
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#if D_INTERNAL_DB_FACE_EXPECTED
    template<typename... Args>
    D_NODISCARD std::expected<re_std::int64_t, int> query_int64f(
        format<Args...> _format,
        Args...         _args
    ) D_NOEXCEPT
    {
        internal::check_varargs<Args...>();

        re_std::int64_t value{};
        const int       result = d_neo4j_query_int64f(m_db,
                                                      &value,
                                                      _format.c_str(),
                                                      _args...);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int query_double(
        double&    _value,
        DStringArg _cypher
    ) D_NOEXCEPT
    {
        return d_neo4j_query_double(m_db,
                                    &_value,
                                    _cypher.c_str());
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<double, int> query_double(
        DStringArg _cypher
    ) D_NOEXCEPT
    {
        double    value{};
        const int result = d_neo4j_query_double(m_db,
                                                &value,
                                                _cypher.c_str());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    template<typename... Args>
    int query_doublef(
        double&         _value,
        format<Args...> _format,
        Args...         _args
    ) D_NOEXCEPT
    {
        internal::check_varargs<Args...>();

        return d_neo4j_query_doublef(m_db,
                                     &_value,
                                     _format.c_str(),
                                     _args...);
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#if D_INTERNAL_DB_FACE_EXPECTED
    template<typename... Args>
    D_NODISCARD std::expected<double, int> query_doublef(
        format<Args...> _format,
        Args...         _args
    ) D_NOEXCEPT
    {
        internal::check_varargs<Args...>();

        double    value{};
        const int result = d_neo4j_query_doublef(m_db,
                                                 &value,
                                                 _format.c_str(),
                                                 _args...);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int query_bool(
        bool&      _value,
        DStringArg _cypher
    ) D_NOEXCEPT
    {
        return d_neo4j_query_bool(m_db,
                                  &_value,
                                  _cypher.c_str());
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<bool, int> query_bool(
        DStringArg _cypher
    ) D_NOEXCEPT
    {
        bool      value{};
        const int result = d_neo4j_query_bool(m_db,
                                              &value,
                                              _cypher.c_str());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    template<typename... Args>
    int query_boolf(
        bool&           _value,
        format<Args...> _format,
        Args...         _args
    ) D_NOEXCEPT
    {
        internal::check_varargs<Args...>();

        return d_neo4j_query_boolf(m_db,
                                   &_value,
                                   _format.c_str(),
                                   _args...);
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#if D_INTERNAL_DB_FACE_EXPECTED
    template<typename... Args>
    D_NODISCARD std::expected<bool, int> query_boolf(
        format<Args...> _format,
        Args...         _args
    ) D_NOEXCEPT
    {
        internal::check_varargs<Args...>();

        bool      value{};
        const int result = d_neo4j_query_boolf(m_db,
                                               &value,
                                               _format.c_str(),
                                               _args...);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int query_text(
        DText&     _value,
        DStringArg _cypher
    ) D_NOEXCEPT
    {
        return d_neo4j_query_text(m_db,
                                  _value.out(),
                                  _cypher.c_str());
    }

    int query_text(
        std::string& _value,
        DStringArg   _cypher
    )
    {
        DText     text_value;
        const int result = d_neo4j_query_text(m_db,
                                              text_value.out(),
                                              _cypher.c_str());

        _value = text_value.str();

        return result;
    }

#if D_INTERNAL_DB_FACE_OPTIONAL
    int query_text(
        std::optional<std::string>& _value,
        DStringArg                  _cypher
    )
    {
        DText     text_value;
        const int result = d_neo4j_query_text(m_db,
                                              text_value.out(),
                                              _cypher.c_str());

        // the text; nothing for null, and for a failure
        if (text_value.is_null())
        {
            _value.reset();
        }
        else
        {
            _value = text_value.str();
        }

        return result;
    }
#endif  // D_INTERNAL_DB_FACE_OPTIONAL

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DText, int> query_text(
        DStringArg _cypher
    ) D_NOEXCEPT
    {
        DText     value{};
        const int result = d_neo4j_query_text(m_db,
                                              value.out(),
                                              _cypher.c_str());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    template<typename... Args>
    int query_textf(
        DText&          _value,
        format<Args...> _format,
        Args...         _args
    ) D_NOEXCEPT
    {
        internal::check_varargs<Args...>();

        return d_neo4j_query_textf(m_db,
                                   _value.out(),
                                   _format.c_str(),
                                   _args...);
    }

    template<typename... Args>
    int query_textf(
        std::string&    _value,
        format<Args...> _format,
        Args...         _args
    )
    {
        internal::check_varargs<Args...>();

        DText     text_value;
        const int result = d_neo4j_query_textf(m_db,
                                               text_value.out(),
                                               _format.c_str(),
                                               _args...);

        _value = text_value.str();

        return result;
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#if D_INTERNAL_DB_FACE_OPTIONAL
    template<typename... Args>
    int query_textf(
        std::optional<std::string>& _value,
        format<Args...>             _format,
        Args...                     _args
    )
    {
        internal::check_varargs<Args...>();

        DText     text_value;
        const int result = d_neo4j_query_textf(m_db,
                                               text_value.out(),
                                               _format.c_str(),
                                               _args...);

        // the text; nothing for null, and for a failure
        if (text_value.is_null())
        {
            _value.reset();
        }
        else
        {
            _value = text_value.str();
        }

        return result;
    }
#endif  // D_INTERNAL_DB_FACE_OPTIONAL

#if D_INTERNAL_DB_FACE_EXPECTED
    template<typename... Args>
    D_NODISCARD std::expected<DText, int> query_textf(
        format<Args...> _format,
        Args...         _args
    ) D_NOEXCEPT
    {
        internal::check_varargs<Args...>();

        DText     value{};
        const int result = d_neo4j_query_textf(m_db,
                                               value.out(),
                                               _format.c_str(),
                                               _args...);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int query_rows(
        DRows&     _value,
        DStringArg _cypher
    ) D_NOEXCEPT
    {
        return d_neo4j_query_rows(m_db,
                                  _value.out(),
                                  _cypher.c_str());
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DRows, int> query_rows(
        DStringArg _cypher
    ) D_NOEXCEPT
    {
        DRows     value{};
        const int result = d_neo4j_query_rows(m_db,
                                              value.out(),
                                              _cypher.c_str());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    template<typename... Args>
    int query_rowsf(
        DRows&          _value,
        format<Args...> _format,
        Args...         _args
    ) D_NOEXCEPT
    {
        internal::check_varargs<Args...>();

        return d_neo4j_query_rowsf(m_db,
                                   _value.out(),
                                   _format.c_str(),
                                   _args...);
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#if D_INTERNAL_DB_FACE_EXPECTED
    template<typename... Args>
    D_NODISCARD std::expected<DRows, int> query_rowsf(
        format<Args...> _format,
        Args...         _args
    ) D_NOEXCEPT
    {
        internal::check_varargs<Args...>();

        DRows     value{};
        const int result = d_neo4j_query_rowsf(m_db,
                                               value.out(),
                                               _format.c_str(),
                                               _args...);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int query_rows_params(
        DRows&                       _rows,
        DStringArg                   _cypher,
        const struct dj_neo4j_entry* _parameters,
        std::size_t                  _count
    ) D_NOEXCEPT
    {
        return d_neo4j_query_rows_params(m_db,
                                         _rows.out(),
                                         _cypher.c_str(),
                                         _parameters,
                                         _count);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DRows, int> query_rows_params(
        DStringArg                   _cypher,
        const struct dj_neo4j_entry* _parameters,
        std::size_t                  _count
    ) D_NOEXCEPT
    {
        DRows     value{};
        const int result = d_neo4j_query_rows_params(m_db,
                                                     value.out(),
                                                     _cypher.c_str(),
                                                     _parameters,
                                                     _count);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int query_rows_params(
        DRows&                     _rows,
        DStringArg                 _cypher,
        const DNeo4jParametersArg& _parameters
    ) D_NOEXCEPT
    {
        return d_neo4j_query_rows_params(m_db,
                                         _rows.out(),
                                         _cypher.c_str(),
                                         _parameters.entries(),
                                         _parameters.count());
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DRows, int> query_rows_params(
        DStringArg                 _cypher,
        const DNeo4jParametersArg& _parameters
    ) D_NOEXCEPT
    {
        DRows     value{};
        const int result = d_neo4j_query_rows_params(m_db,
                                                     value.out(),
                                                     _cypher.c_str(),
                                                     _parameters.entries(),
                                                     _parameters.count());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    // summary - what the server said of the latest statement, its pointers good
    // until the next one ends
    int summary(
        struct dj_neo4j_summary& _summary
    ) const D_NOEXCEPT
    {
        return d_neo4j_summary(m_db,
                               &_summary);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<struct dj_neo4j_summary, int> summary() const D_NOEXCEPT
    {
        dj_neo4j_summary value{};
        const int        result = d_neo4j_summary(m_db,
                                                  &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    // 1.4.2.6
    // Cursors
    //   neo4j_cursor.h's opening, into a face::DNeo4jCursor, whose members its
    // other functions are.
    int query_cursor(
        DNeo4jCursor& _cursor,
        DStringArg    _cypher
    ) D_NOEXCEPT
    {
        return query_cursor(_cursor,
                            _cypher,
                            D_NULLPTR,
                            0u);
    }

    int query_cursor(
        DNeo4jCursor&                _cursor,
        DStringArg                   _cypher,
        const struct dj_neo4j_entry* _parameters,
        std::size_t                  _count
    ) D_NOEXCEPT
    {
        return d_neo4j_query_cursor(m_db,
                                    _cursor.out(),
                                    _cypher.c_str(),
                                    _parameters,
                                    _count);
    }

    int query_cursor(
        DNeo4jCursor&              _cursor,
        DStringArg                 _cypher,
        const DNeo4jParametersArg& _parameters
    ) D_NOEXCEPT
    {
        return d_neo4j_query_cursor(m_db,
                                    _cursor.out(),
                                    _cypher.c_str(),
                                    _parameters.entries(),
                                    _parameters.count());
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DNeo4jCursor, int> query_cursor(
        DStringArg                 _cypher,
        const DNeo4jParametersArg& _parameters = DNeo4jParametersArg()
    ) D_NOEXCEPT
    {
        DNeo4jCursor value{};
        const int    result = query_cursor(value,
                                           _cypher,
                                           _parameters);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    // 1.4.2.7
    // Transactions
    //   neo4j_transaction.h; face::DTransaction guards them.

    /**
     * @brief Begins a transaction in a mode, as d_neo4j_begin_with does, for
     *        face::DTransaction.
     *
     * @param[in] _mode  its options, or `NULL` for one that may write.
     * @return d_neo4j_begin_with's result.
     */
    int begin_transaction(
        transaction_mode _mode
    ) D_NOEXCEPT
    {
        return d_neo4j_begin_with(m_db,
                                  _mode);
    }

    int begin() D_NOEXCEPT
    {
        return d_neo4j_begin(m_db);
    }

    int begin_with(
        const struct dj_neo4j_transaction_options* _options
    ) D_NOEXCEPT
    {
        return d_neo4j_begin_with(m_db,
                                  _options);
    }

    int commit() D_NOEXCEPT
    {
        return d_neo4j_commit(m_db);
    }

    int rollback() D_NOEXCEPT
    {
        return d_neo4j_rollback(m_db);
    }

    D_NODISCARD bool in_transaction() const D_NOEXCEPT
    {
        return d_neo4j_in_transaction(m_db);
    }

    D_NODISCARD bool in_failed_transaction() const D_NOEXCEPT
    {
        return d_neo4j_in_failed_transaction(m_db);
    }

    int transact(
        const struct dj_neo4j_transaction_options* _options,
        dj_neo4j_work_fn                           _work,
        void*                                      _user
    ) D_NOEXCEPT
    {
        return d_neo4j_transact(m_db,
                                _options,
                                _work,
                                _user);
    }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    /**
     * @brief Runs a callable in a transaction of its own, commits it, and runs
     *        it again when it failed in a way that may pass, as
     *        d_neo4j_transact does.
     *
     * @param[in] _options  how each transaction is begun, and how long to go
     *                      on; `nullptr` for the defaults.
     * @param[in] _work     called with this face, more than once perhaps;
     *                      returns 0 for the transaction to be committed, and
     *                      else the result that stopped it.
     * @return d_neo4j_transact's result.
     * @post What `_work` threw has rolled the transaction back, and is thrown
     *       on.
     */
    template<typename Work>
    int transact(
        const struct dj_neo4j_transaction_options* _options,
        Work&&                                     _work
    )
    {
        typedef typename std::remove_reference<Work>::type work_type;

        internal::neo4j_work<DNeo4j, work_type> carried =
        {
            this,
            &_work,
            nullptr
        };
        const int                               result  =
            d_neo4j_transact(m_db,
                             _options,
                             &internal::neo4j_work<DNeo4j, work_type>::run,
                             &carried);

        // what was thrown goes on from here
        if (carried.thrown)
        {
            std::rethrow_exception(carried.thrown);
        }

        return result;
    }

    // transact - with the defaults
    template<typename Work>
    int transact(
        Work&& _work
    )
    {
        return transact(nullptr,
                        static_cast<Work&&>(_work));
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    // 1.4.2.8
    // Databases
    //   neo4j_database.h.
    D_NODISCARD bool has_database(
        DStringArg _name
    ) const D_NOEXCEPT
    {
        return d_neo4j_has_database(m_db,
                                    _name.c_str());
    }

    int has_database_s(
        DStringArg _name,
        bool&      _exists
    ) const D_NOEXCEPT
    {
        return d_neo4j_has_database_s(m_db,
                                      _name.c_str(),
                                      &_exists);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<bool, int> has_database_s(
        DStringArg _name
    ) const D_NOEXCEPT
    {
        bool      value{};
        const int result = d_neo4j_has_database_s(m_db,
                                                  _name.c_str(),
                                                  &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int create_database(
        DStringArg _name,
        unsigned   _flags
    ) D_NOEXCEPT
    {
        return d_neo4j_create_database(m_db,
                                       _name.c_str(),
                                       _flags);
    }

    int drop_database(
        DStringArg _name,
        unsigned   _flags
    ) D_NOEXCEPT
    {
        return d_neo4j_drop_database(m_db,
                                     _name.c_str(),
                                     _flags);
    }

    int list_databases(
        DNameList& _names
    ) const D_NOEXCEPT
    {
        return d_neo4j_list_databases(m_db,
                                      _names.out());
    }

    int list_databases(
        std::vector<std::string>& _names
    ) const
    {
        DNameList names;
        const int result = d_neo4j_list_databases(m_db,
                                                  names.out());

        names.to_vector(_names);

        return result;
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DNameList, int> list_databases() const D_NOEXCEPT
    {
        DNameList value{};
        const int result = d_neo4j_list_databases(m_db,
                                                  value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int current_database(
        DText& _name
    ) const D_NOEXCEPT
    {
        return d_neo4j_current_database(m_db,
                                        _name.out());
    }

    int current_database(
        std::string& _name
    ) const
    {
        DText     text_value;
        const int result = d_neo4j_current_database(m_db,
                                                    text_value.out());

        _name = text_value.str();

        return result;
    }

#if D_INTERNAL_DB_FACE_OPTIONAL
    int current_database(
        std::optional<std::string>& _name
    ) const
    {
        DText     text_value;
        const int result = d_neo4j_current_database(m_db,
                                                    text_value.out());

        // the text; nothing for null, and for a failure
        if (text_value.is_null())
        {
            _name.reset();
        }
        else
        {
            _name = text_value.str();
        }

        return result;
    }
#endif  // D_INTERNAL_DB_FACE_OPTIONAL

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DText, int> current_database() const D_NOEXCEPT
    {
        DText     value{};
        const int result = d_neo4j_current_database(m_db,
                                                    value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    // 1.4.2.9
    // Labels, types and properties
    //   neo4j_schema.h, 2 to 4. A deletion's count may be left out.
    D_NODISCARD bool has_label(
        DStringArg _label
    ) const D_NOEXCEPT
    {
        return d_neo4j_has_label(m_db,
                                 _label.c_str());
    }

    int has_label_s(
        DStringArg _label,
        bool&      _exists
    ) const D_NOEXCEPT
    {
        return d_neo4j_has_label_s(m_db,
                                   _label.c_str(),
                                   &_exists);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<bool, int> has_label_s(
        DStringArg _label
    ) const D_NOEXCEPT
    {
        bool      value{};
        const int result = d_neo4j_has_label_s(m_db,
                                               _label.c_str(),
                                               &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int list_labels(
        DNameList& _names
    ) const D_NOEXCEPT
    {
        return d_neo4j_list_labels(m_db,
                                   _names.out());
    }

    int list_labels(
        std::vector<std::string>& _names
    ) const
    {
        DNameList names;
        const int result = d_neo4j_list_labels(m_db,
                                               names.out());

        names.to_vector(_names);

        return result;
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DNameList, int> list_labels() const D_NOEXCEPT
    {
        DNameList value{};
        const int result = d_neo4j_list_labels(m_db,
                                               value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int count_nodes(
        DStringArg       _label,
        re_std::int64_t& _count
    ) const D_NOEXCEPT
    {
        return d_neo4j_count_nodes(m_db,
                                   _label.c_str(),
                                   &_count);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<re_std::int64_t, int> count_nodes(
        DStringArg _label
    ) const D_NOEXCEPT
    {
        re_std::int64_t value{};
        const int       result = d_neo4j_count_nodes(m_db,
                                                     _label.c_str(),
                                                     &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int delete_nodes(
        DStringArg       _label,
        re_std::int64_t& _deleted
    ) D_NOEXCEPT
    {
        return d_neo4j_delete_nodes(m_db,
                                    _label.c_str(),
                                    &_deleted);
    }

    int delete_nodes(
        DStringArg _label
    ) D_NOEXCEPT
    {
        return d_neo4j_delete_nodes(m_db,
                                    _label.c_str(),
                                    D_NULLPTR);
    }

    D_NODISCARD bool has_relationship_type(
        DStringArg _type
    ) const D_NOEXCEPT
    {
        return d_neo4j_has_relationship_type(m_db,
                                             _type.c_str());
    }

    int has_relationship_type_s(
        DStringArg _type,
        bool&      _exists
    ) const D_NOEXCEPT
    {
        return d_neo4j_has_relationship_type_s(m_db,
                                               _type.c_str(),
                                               &_exists);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<bool, int> has_relationship_type_s(
        DStringArg _type
    ) const D_NOEXCEPT
    {
        bool      value{};
        const int result = d_neo4j_has_relationship_type_s(m_db,
                                                           _type.c_str(),
                                                           &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int list_relationship_types(
        DNameList& _names
    ) const D_NOEXCEPT
    {
        return d_neo4j_list_relationship_types(m_db,
                                               _names.out());
    }

    int list_relationship_types(
        std::vector<std::string>& _names
    ) const
    {
        DNameList names;
        const int result = d_neo4j_list_relationship_types(m_db,
                                                           names.out());

        names.to_vector(_names);

        return result;
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DNameList, int> list_relationship_types() const D_NOEXCEPT
    {
        DNameList value{};
        const int result = d_neo4j_list_relationship_types(m_db,
                                                           value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int count_relationships(
        DStringArg       _type,
        re_std::int64_t& _count
    ) const D_NOEXCEPT
    {
        return d_neo4j_count_relationships(m_db,
                                           _type.c_str(),
                                           &_count);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<re_std::int64_t, int> count_relationships(
        DStringArg _type
    ) const D_NOEXCEPT
    {
        re_std::int64_t value{};
        const int       result = d_neo4j_count_relationships(m_db,
                                                             _type.c_str(),
                                                             &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int delete_relationships(
        DStringArg       _type,
        re_std::int64_t& _deleted
    ) D_NOEXCEPT
    {
        return d_neo4j_delete_relationships(m_db,
                                            _type.c_str(),
                                            &_deleted);
    }

    int delete_relationships(
        DStringArg _type
    ) D_NOEXCEPT
    {
        return d_neo4j_delete_relationships(m_db,
                                            _type.c_str(),
                                            D_NULLPTR);
    }

    D_NODISCARD bool has_property(
        DStringArg _label,
        DStringArg _property,
        unsigned   _flags
    ) const D_NOEXCEPT
    {
        return d_neo4j_has_property(m_db,
                                    _label.c_str(),
                                    _property.c_str(),
                                    _flags);
    }

    int has_property_s(
        DStringArg _label,
        DStringArg _property,
        unsigned   _flags,
        bool&      _exists
    ) const D_NOEXCEPT
    {
        return d_neo4j_has_property_s(m_db,
                                      _label.c_str(),
                                      _property.c_str(),
                                      _flags,
                                      &_exists);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<bool, int> has_property_s(
        DStringArg _label,
        DStringArg _property,
        unsigned   _flags
    ) const D_NOEXCEPT
    {
        bool      value{};
        const int result = d_neo4j_has_property_s(m_db,
                                                  _label.c_str(),
                                                  _property.c_str(),
                                                  _flags,
                                                  &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int list_properties(
        DStringArg _label,
        unsigned   _flags,
        DNameList& _names
    ) const D_NOEXCEPT
    {
        return d_neo4j_list_properties(m_db,
                                       _label.c_str(),
                                       _flags,
                                       _names.out());
    }

    int list_properties(
        DStringArg                _label,
        unsigned                  _flags,
        std::vector<std::string>& _names
    ) const
    {
        DNameList names;
        const int result = d_neo4j_list_properties(m_db,
                                                   _label.c_str(),
                                                   _flags,
                                                   names.out());

        names.to_vector(_names);

        return result;
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DNameList, int> list_properties(
        DStringArg _label,
        unsigned   _flags
    ) const D_NOEXCEPT
    {
        DNameList value{};
        const int result = d_neo4j_list_properties(m_db,
                                                   _label.c_str(),
                                                   _flags,
                                                   value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    // 1.4.2.10
    // Constraints and indexes
    //   neo4j_schema.h, 5 and 6.
    D_NODISCARD bool has_constraint(
        DStringArg _name
    ) const D_NOEXCEPT
    {
        return d_neo4j_has_constraint(m_db,
                                      _name.c_str());
    }

    int has_constraint_s(
        DStringArg _name,
        bool&      _exists
    ) const D_NOEXCEPT
    {
        return d_neo4j_has_constraint_s(m_db,
                                        _name.c_str(),
                                        &_exists);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<bool, int> has_constraint_s(
        DStringArg _name
    ) const D_NOEXCEPT
    {
        bool      value{};
        const int result = d_neo4j_has_constraint_s(m_db,
                                                    _name.c_str(),
                                                    &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int create_constraint(
        DStringArg _name,
        DStringArg _label,
        DStringArg _requirement,
        unsigned   _flags
    ) D_NOEXCEPT
    {
        return d_neo4j_create_constraint(m_db,
                                         _name.c_str(),
                                         _label.c_str(),
                                         _requirement.c_str(),
                                         _flags);
    }

    int drop_constraint(
        DStringArg _name,
        unsigned   _flags
    ) D_NOEXCEPT
    {
        return d_neo4j_drop_constraint(m_db,
                                       _name.c_str(),
                                       _flags);
    }

    int list_constraints(
        DStringArg _label,
        unsigned   _flags,
        DNameList& _names
    ) const D_NOEXCEPT
    {
        return d_neo4j_list_constraints(m_db,
                                        _label.c_str(),
                                        _flags,
                                        _names.out());
    }

    int list_constraints(
        DStringArg                _label,
        unsigned                  _flags,
        std::vector<std::string>& _names
    ) const
    {
        DNameList names;
        const int result = d_neo4j_list_constraints(m_db,
                                                    _label.c_str(),
                                                    _flags,
                                                    names.out());

        names.to_vector(_names);

        return result;
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DNameList, int> list_constraints(
        DStringArg _label,
        unsigned   _flags
    ) const D_NOEXCEPT
    {
        DNameList value{};
        const int result = d_neo4j_list_constraints(m_db,
                                                    _label.c_str(),
                                                    _flags,
                                                    value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int describe_constraints(
        DStringArg _label,
        unsigned   _flags,
        DRows&     _rows
    ) const D_NOEXCEPT
    {
        return d_neo4j_describe_constraints(m_db,
                                            _label.c_str(),
                                            _flags,
                                            _rows.out());
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DRows, int> describe_constraints(
        DStringArg _label,
        unsigned   _flags
    ) const D_NOEXCEPT
    {
        DRows     value{};
        const int result = d_neo4j_describe_constraints(m_db,
                                                        _label.c_str(),
                                                        _flags,
                                                        value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    D_NODISCARD bool has_index(
        DStringArg _name
    ) const D_NOEXCEPT
    {
        return d_neo4j_has_index(m_db,
                                 _name.c_str());
    }

    int has_index_s(
        DStringArg _name,
        bool&      _exists
    ) const D_NOEXCEPT
    {
        return d_neo4j_has_index_s(m_db,
                                   _name.c_str(),
                                   &_exists);
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<bool, int> has_index_s(
        DStringArg _name
    ) const D_NOEXCEPT
    {
        bool      value{};
        const int result = d_neo4j_has_index_s(m_db,
                                               _name.c_str(),
                                               &value);

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int create_index(
        DStringArg _name,
        DStringArg _label,
        DStringArg _properties,
        DStringArg _options,
        unsigned   _flags
    ) D_NOEXCEPT
    {
        return d_neo4j_create_index(m_db,
                                    _name.c_str(),
                                    _label.c_str(),
                                    _properties.c_str(),
                                    _options.c_str(),
                                    _flags);
    }

    int drop_index(
        DStringArg _name,
        unsigned   _flags
    ) D_NOEXCEPT
    {
        return d_neo4j_drop_index(m_db,
                                  _name.c_str(),
                                  _flags);
    }

    int await_indexes(
        DStringArg _name,
        unsigned   _seconds
    ) D_NOEXCEPT
    {
        return d_neo4j_await_indexes(m_db,
                                     _name.c_str(),
                                     _seconds);
    }

    int list_indexes(
        DStringArg _label,
        unsigned   _flags,
        DNameList& _names
    ) const D_NOEXCEPT
    {
        return d_neo4j_list_indexes(m_db,
                                    _label.c_str(),
                                    _flags,
                                    _names.out());
    }

    int list_indexes(
        DStringArg                _label,
        unsigned                  _flags,
        std::vector<std::string>& _names
    ) const
    {
        DNameList names;
        const int result = d_neo4j_list_indexes(m_db,
                                                _label.c_str(),
                                                _flags,
                                                names.out());

        names.to_vector(_names);

        return result;
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DNameList, int> list_indexes(
        DStringArg _label,
        unsigned   _flags
    ) const D_NOEXCEPT
    {
        DNameList value{};
        const int result = d_neo4j_list_indexes(m_db,
                                                _label.c_str(),
                                                _flags,
                                                value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int describe_indexes(
        DStringArg _label,
        unsigned   _flags,
        DRows&     _rows
    ) const D_NOEXCEPT
    {
        return d_neo4j_describe_indexes(m_db,
                                        _label.c_str(),
                                        _flags,
                                        _rows.out());
    }

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DRows, int> describe_indexes(
        DStringArg _label,
        unsigned   _flags
    ) const D_NOEXCEPT
    {
        DRows     value{};
        const int result = d_neo4j_describe_indexes(m_db,
                                                    _label.c_str(),
                                                    _flags,
                                                    value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    // 1.4.2.11
    // Settings
    //   neo4j_settings.h.
    int set_access(
        enum dj_neo4j_access _access
    ) D_NOEXCEPT
    {
        return d_neo4j_set_access(m_db,
                                  _access);
    }

    D_NODISCARD enum dj_neo4j_access get_access() const D_NOEXCEPT
    {
        return d_neo4j_get_access(m_db);
    }

    int set_transaction_timeout(
        long _milliseconds
    ) D_NOEXCEPT
    {
        return d_neo4j_set_transaction_timeout(m_db,
                                               _milliseconds);
    }

    D_NODISCARD long get_transaction_timeout() const D_NOEXCEPT
    {
        return d_neo4j_get_transaction_timeout(m_db);
    }

    int set_fetch_size(
        re_std::int64_t _records
    ) D_NOEXCEPT
    {
        return d_neo4j_set_fetch_size(m_db,
                                      _records);
    }

    D_NODISCARD re_std::int64_t get_fetch_size() const D_NOEXCEPT
    {
        return d_neo4j_get_fetch_size(m_db);
    }

    int get_server_setting(
        DStringArg _name,
        DText&     _value
    ) const D_NOEXCEPT
    {
        return d_neo4j_get_server_setting(m_db,
                                          _name.c_str(),
                                          _value.out());
    }

    int get_server_setting(
        DStringArg   _name,
        std::string& _value
    ) const
    {
        DText     text_value;
        const int result = d_neo4j_get_server_setting(m_db,
                                                      _name.c_str(),
                                                      text_value.out());

        _value = text_value.str();

        return result;
    }

#if D_INTERNAL_DB_FACE_OPTIONAL
    int get_server_setting(
        DStringArg                  _name,
        std::optional<std::string>& _value
    ) const
    {
        DText     text_value;
        const int result = d_neo4j_get_server_setting(m_db,
                                                      _name.c_str(),
                                                      text_value.out());

        // the text; nothing for null, and for a failure
        if (text_value.is_null())
        {
            _value.reset();
        }
        else
        {
            _value = text_value.str();
        }

        return result;
    }
#endif  // D_INTERNAL_DB_FACE_OPTIONAL

#if D_INTERNAL_DB_FACE_EXPECTED
    D_NODISCARD std::expected<DText, int> get_server_setting(
        DStringArg _name
    ) const D_NOEXCEPT
    {
        DText     value{};
        const int result = d_neo4j_get_server_setting(m_db,
                                                      _name.c_str(),
                                                      value.out());

        // the value, or the layer's result when it failed
        if (result != 0)
        {
            return std::unexpected(result);
        }

        return value;
    }
#endif  // D_INTERNAL_DB_FACE_EXPECTED

    int set_server_setting(
        DStringArg _name,
        DStringArg _value
    ) D_NOEXCEPT
    {
        return d_neo4j_set_server_setting(m_db,
                                          _name.c_str(),
                                          _value.c_str());
    }

    // 1.4.2.12
    // Maintenance
    //   neo4j_maintenance.h.
    int analyze(
        DStringArg _index
    ) D_NOEXCEPT
    {
        return d_neo4j_analyze(m_db,
                               _index.c_str());
    }

    int replan(
        unsigned _seconds
    ) D_NOEXCEPT
    {
        return d_neo4j_replan(m_db,
                              _seconds);
    }

    int clear_query_caches() D_NOEXCEPT
    {
        return d_neo4j_clear_query_caches(m_db);
    }

    int checkpoint() D_NOEXCEPT
    {
        return d_neo4j_checkpoint(m_db);
    }

private:
    D_DELETED_FN_MSG(DNeo4j(const DNeo4j&),
                     "a face owns its handle; move it")
    D_DELETED_FN_MSG(DNeo4j& operator=(const DNeo4j&),
                     "a face owns its handle; move it")

    // m_take - a connection's result; the handle made replaces the face's when
    // it succeeded
    int m_take(
        int              _result,
        struct dj_neo4j* _made
    ) D_NOEXCEPT
    {
        // a failed connection made nothing to keep
        if (_result == 0)
        {
            reset(_made);
        }

        return _result;
    }

    struct dj_neo4j* m_db;
};

// 1.5    Swapping
//------------------------------------------------------------------------------
// swapping - the two trade places, as std::swap would have them, for code that
// swaps unqualified
inline
void
swap(
    DNeo4jValue& _left,
    DNeo4jValue& _right
) D_NOEXCEPT
{
    _left.swap(_right);

    return;
}

inline
void
swap(
    DNeo4jCursor& _left,
    DNeo4jCursor& _right
) D_NOEXCEPT
{
    _left.swap(_right);

    return;
}

inline
void
swap(
    DNeo4j& _left,
    DNeo4j& _right
) D_NOEXCEPT
{
    _left.swap(_right);

    return;
}


//==============================================================================
// 2.  COST
//==============================================================================

// 2.1    Sizes and moves
//------------------------------------------------------------------------------
// the face is its handle, a cursor and a value each its pointer, and an
// argument what the layer takes: an array of one is an array of the other,
// which is how the layer reads it. From C++11 what owns moves without throwing
// (db_face.hpp, 6)
D_STATIC_ASSERT(sizeof(DNeo4j) == sizeof(struct dj_neo4j*),
                "face::DNeo4j is its handle, and no more");
D_STATIC_ASSERT(sizeof(DNeo4jCursor) == sizeof(struct dj_neo4j_cursor*),
                "face::DNeo4jCursor is its cursor, and no more");
D_STATIC_ASSERT(sizeof(DNeo4jValue) == sizeof(struct dj_neo4j_value*),
                "face::DNeo4jValue is its value's address, and no more");
D_STATIC_ASSERT(sizeof(DNeo4jValueView) == sizeof(struct dj_neo4j_value*),
                "face::DNeo4jValueView is an address, and no more");
D_STATIC_ASSERT(sizeof(DNeo4jValueArg) == sizeof(struct dj_neo4j_value),
                "face::DNeo4jValueArg is the layer's value, and no more");
D_STATIC_ASSERT(sizeof(DNeo4jParameter) == sizeof(struct dj_neo4j_entry),
                "face::DNeo4jParameter is the layer's entry, and no more");
#if D_MOVE_ENABLED
D_STATIC_ASSERT( ( (std::is_nothrow_move_constructible<DNeo4j>::value) &&
                   (std::is_nothrow_move_assignable<DNeo4j>::value) ),
                 "face::DNeo4j moves without throwing");
D_STATIC_ASSERT( ( (std::is_nothrow_move_constructible<DNeo4jCursor>::value) &&
                   (std::is_nothrow_move_assignable<DNeo4jCursor>::value) ),
                 "face::DNeo4jCursor moves without throwing");
D_STATIC_ASSERT( ( (std::is_nothrow_move_constructible<DNeo4jValue>::value) &&
                   (std::is_nothrow_move_assignable<DNeo4jValue>::value) ),
                 "face::DNeo4jValue moves without throwing");
#endif  // D_MOVE_ENABLED

}  // namespace face
}  // namespace db
}  // namespace djinterp

#endif  // defined(INT64_MAX)


#endif  // DJINTERP_DB_NEO4J_FACE_HPP
