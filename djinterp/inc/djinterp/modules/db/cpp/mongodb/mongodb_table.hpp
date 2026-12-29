/*******************************************************************************
* djinterp [db]                                                mongodb_table.hpp
*
* A collection of a MongoDB database held in memory: its documents, read,
* changed in place, and written back.
*   DMongoTable binds one collection, or view, of the database a
* DMongoConnection reaches to a cache of its documents. refresh() reads them
* - every one, or those a filter, a sort and a page select - each beside
* its key, {"_id": ...}, the filter that finds the document it was read as
* (d_mongodb_find_keyed); the cache is then read and changed document by
* document, and commit() writes back what changed: a document the cache no
* longer holds is deleted, a changed one replaced, by its key, and a new one
* inserted; no other document is touched. Documents are canonical Extended
* JSON, as read and as written, so that every value keeps its type: an
* int64 stays an int64, a date a date.
*   commit() writes as one unit, in a transaction of its own, where the
* deployment has transactions (a replica set, a sharded cluster, a load
* balancer); inside one the program began, as part of it, which MongoDB has
* no savepoint to spare: a failure there leaves the program's transaction to
* the program, failed on the server where a write itself failed. A
* standalone server has no transactions, and a commit there is refused
* unless set_atomic(false) lets it write without one, in order, a failure
* keeping the writes before it.
*   The table is MongoDB's own, not DDatabaseTable, whose cache and writes
* are SQL's rows and statements: a document is not a row of columns, and
* its fields' types are BSON's, which the generic value cannot carry back
* (an int32 and an int64 are one integer there). The table's members keep
* DDatabaseTable's names where they mean the same - refresh, commit,
* is_dirty, exists, create_table, drop_table, rename_table, truncate_table,
* row_count_remote - and its other settings, with no meaning here, it has
* not (db_audit.md, 12).
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/db/cpp/mongodb/mongodb_table.hpp"
*     using namespace djinterp::db;
*     mongodb::DMongoTable<> orders(db, "orders");
*     orders.set_filter("{\"open\": true}");
*     orders.set_sort("{\"n\": -1}");
*     orders.refresh();
*     orders.add_document("{\"n\": 8, \"open\": true}");
*     orders.commit();
*
* OPTIONS
* -------
*   set_filter, set_sort, set_limit and set_offset choose the documents
* refresh() reads; set_atomic, whether commit() writes in a transaction of its
* own.
*
* CONFIGURATION
* -------------
*   C++17, and the connection's own; the table has no knob of its own.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/modules/db/cpp/mongodb/mongodb_table.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.23
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DOCUMENTS
    ---------
    1.  The cache's documents
         1.  DMongoDocument
2.  MONGODB TABLE
    -------------
    1.  The class
         1.  DMongoTable
*/

#ifndef DJINTERP_DB_MONGODB_TABLE_HPP
#define DJINTERP_DB_MONGODB_TABLE_HPP 1

// djinterp
#include "../../../../env/env.h"  // D_ENV_LANG_IS_CPP17_OR_HIGHER: the floor

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>    // std::size_t
#include <map>        // std::map
#include <memory>     // std::unique_ptr
#include <optional>   // std::optional, std::nullopt
#include <set>        // std::set
#include <stdexcept>  // std::out_of_range
#include <string>     // std::string, std::to_string
#include <utility>    // std::move, std::exchange
#include <vector>     // std::vector
// djinterp
#include "../../../../cpp/djinterp.hpp"  // framework root
#include "../db_failure.hpp"             // DFailure, DResult,
                                         // broken_precondition
#include "../database.hpp"               // DTransaction
#include "../database_statement.hpp"     // DBufferedResultSet
#include "./mongodb.hpp"                 // DMongoConnection
// re_std
#include "../../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::int64_t


NS_DJINTERP
NS_DB
NS_MONGODB


//==============================================================================
// 1.  DOCUMENTS
//==============================================================================

// 1.1    The cache's documents
//------------------------------------------------------------------------------
// 1.1.1
// DMongoDocument
//   struct: one document of a DMongoTable's cache: its key, {"_id": ...},
// the filter that finds the document of the database it was read as, or
// std::nullopt for one the cache never read, which a commit inserts; and the
// document, as canonical Extended JSON. A document's own _id must stay the
// key's, which a replacement cannot change.
struct DMongoDocument
{
    std::optional<std::string> m_key;
    std::string                m_document;
};


//==============================================================================
// 2.  MONGODB TABLE
//==============================================================================

// 2.1    The class
//------------------------------------------------------------------------------
// 2.1.1
// DMongoTable
//   class template: a collection of the database a DMongoConnection reaches,
// its current one, and a cache of its documents, as the banner describes.
// The table holds a pointer to the connection, which must outlive it, and
// every exchange with the database goes through it. Config is carried for
// what builds on the table (config_type), and read by nothing here.
//   Element access is checked: a position past the end breaks a
// precondition, std::out_of_range where exceptions are on, the program
// ended where they are off (db_failure.hpp). Every member that reaches the
// database returns its failure as the connection's operations do, a
// connection failure when the table has no open connection. Not copyable;
// movable, the table moved from bound to no connection and holding nothing.
//
// Usage:
//     DMongoConnection   db("mongodb://db.example/shop?replicaSet=rs0");
//     DMongoTable<>      orders(db, "orders");
//
//     if (DResult<void> opened = db.connect(); !opened)
//     {
//         // opened.error().m_kind, .m_code, .m_message
//     }
//     orders.set_filter(R"({"status": "open"})");
//     orders.refresh();                    // the open orders
//     orders.set_document(0, changed);     // canonical Extended JSON
//     orders.remove_document(1);
//     orders.commit();                     // a replace and a delete, as one
template<typename Config = void>
class DMongoTable
{
public:
    // identity and container - the table, its connection, and its
    // documents
    using self_type       = DMongoTable<Config>;
    using config_type     = Config;
    using connection_type = DMongoConnection;
    using value_type      = DMongoDocument;
    using size_type       = std::size_t;
    using storage_type    = std::vector<DMongoDocument>;
    using const_iterator  = typename storage_type::const_iterator;

    // construction - bound to no connection; or to a connection and a
    // collection's name. Nothing is read: refresh() reads the documents
    DMongoTable()
        : m_connection(nullptr),
          m_atomic(true),
          m_dirty(false),
          m_stale(true),
          m_keyless(false)
    {}

    DMongoTable(
        DMongoConnection& _connection,
        std::string       _collection
    )
        : m_connection(&_connection),
          m_collection(std::move(_collection)),
          m_atomic(true),
          m_dirty(false),
          m_stale(true),
          m_keyless(false)
    {}

    DMongoTable(
        const DMongoTable& _other
    ) = delete;

    DMongoTable& operator=(
        const DMongoTable& _other
    ) = delete;

    DMongoTable(
        DMongoTable&& _other
    ) noexcept
        : m_connection(std::exchange(_other.m_connection,
                                     nullptr)),
          m_collection(std::move(_other.m_collection)),
          m_filter(std::move(_other.m_filter)),
          m_sort(std::move(_other.m_sort)),
          m_limit(_other.m_limit),
          m_offset(_other.m_offset),
          m_atomic(_other.m_atomic),
          m_dirty(_other.m_dirty),
          m_stale(_other.m_stale),
          m_keyless(_other.m_keyless),
          m_documents(std::move(_other.m_documents)),
          m_read(std::move(_other.m_read))
    {
        _other.m_reset_moved();
    }

    DMongoTable& operator=(
        DMongoTable&& _other
    ) noexcept
    {
        // the other's state, and the other left bound to nothing
        if (this != &_other)
        {
            m_connection = std::exchange(_other.m_connection,
                                         nullptr);
            m_collection = std::move(_other.m_collection);
            m_filter     = std::move(_other.m_filter);
            m_sort       = std::move(_other.m_sort);
            m_limit      = _other.m_limit;
            m_offset     = _other.m_offset;
            m_atomic     = _other.m_atomic;
            m_dirty      = _other.m_dirty;
            m_stale      = _other.m_stale;
            m_keyless    = _other.m_keyless;
            m_documents  = std::move(_other.m_documents);
            m_read       = std::move(_other.m_read);
            _other.m_reset_moved();
        }

        return *this;
    }

    ~DMongoTable() = default;

    // capacity - the documents the cache holds
    size_type size() const noexcept
    {
        return m_documents.size();
    }

    bool empty() const noexcept
    {
        return m_documents.empty();
    }

    // access - a document of the cache, its key, and its text, by position;
    // a position past the end breaks a precondition, std::out_of_range
    const DMongoDocument& at(
        size_type _index
    ) const
    {
        m_check_index(_index,
                      "at");

        return m_documents[_index];
    }

    const DMongoDocument& operator[](
        size_type _index
    ) const
    {
        return at(_index);
    }

    const std::optional<std::string>& key(
        size_type _index
    ) const
    {
        return at(_index).m_key;
    }

    const std::string& document(
        size_type _index
    ) const
    {
        return at(_index).m_document;
    }

    // iteration - over the cache's documents, which change through the
    // members below alone
    const_iterator begin() const noexcept
    {
        return m_documents.cbegin();
    }

    const_iterator end() const noexcept
    {
        return m_documents.cend();
    }

    // changing the cache - a document replaced, its key kept; a document
    // added, with no key, which commit() inserts, its index returned; one
    // removed, which commit() deletes where it was read; and every one
    // removed. A position past the end breaks a precondition,
    // std::out_of_range; nothing reaches the database before commit()
    void set_document(
        size_type   _index,
        std::string _document
    )
    {
        m_check_index(_index,
                      "set_document");
        m_documents[_index].m_document = std::move(_document);
        m_dirty                      = true;

        return;
    }

    size_type add_document(
        std::string _document
    )
    {
        m_documents.push_back({ std::nullopt, std::move(_document) });
        m_dirty = true;

        return (m_documents.size() - 1u);
    }

    void remove_document(
        size_type _index
    )
    {
        m_check_index(_index,
                      "remove_document");
        m_documents.erase(m_documents.begin() +
                          static_cast<std::ptrdiff_t>(_index));
        m_dirty = true;

        return;
    }

    void clear() noexcept
    {
        m_dirty = ( (m_dirty) ||
                    (!m_documents.empty()) );
        m_documents.clear();

        return;
    }

    // connection - the connection the table is bound to, nullptr for none;
    // binding another forgets the documents read, the cache keeping its
    // documents as ones the new connection's collection has not seen
    DMongoConnection* get_connection() noexcept
    {
        return m_connection;
    }

    const DMongoConnection* get_connection() const noexcept
    {
        return m_connection;
    }

    void set_connection(
        DMongoConnection* _connection
    )
    {
        m_connection = _connection;
        m_forget_read();

        return;
    }

    // is_connected - whether the table is bound to a connection that is open
    bool is_connected() const noexcept
    {
        return ( (m_connection) &&
                 (m_connection->is_connected()) );
    }

    // identity - the collection's name, in the connection's current
    // database; setting another forgets the documents read, as
    // set_connection does
    const std::string& table_name() const noexcept
    {
        return m_collection;
    }

    void set_table_name(
        std::string _collection
    )
    {
        m_collection = std::move(_collection);
        m_forget_read();

        return;
    }

    // query - what refresh() reads: the filter, a JSON document ("" for
    // every document); the sort, a JSON document ({"qty": -1}); and a page,
    // its size and the documents before it skipped; each makes the cache
    // stale
    void set_filter(
        std::string _filter
    )
    {
        m_filter = std::move(_filter);
        m_stale  = true;

        return;
    }

    const std::string& get_filter() const noexcept
    {
        return m_filter;
    }

    void set_sort(
        std::string _sort
    )
    {
        m_sort  = std::move(_sort);
        m_stale = true;

        return;
    }

    const std::string& get_sort() const noexcept
    {
        return m_sort;
    }

    void set_limit(
        std::optional<size_type> _limit
    )
    {
        m_limit = _limit;
        m_stale = true;

        return;
    }

    std::optional<size_type> get_limit() const noexcept
    {
        return m_limit;
    }

    void set_offset(
        std::optional<size_type> _offset
    )
    {
        m_offset = _offset;
        m_stale  = true;

        return;
    }

    std::optional<size_type> get_offset() const noexcept
    {
        return m_offset;
    }

    // atomic - whether commit() must write as one unit, and so refuses on a
    // deployment without transactions; true unless set false
    void set_atomic(
        bool _atomic
    ) noexcept
    {
        m_atomic = _atomic;

        return;
    }

    bool is_atomic() const noexcept
    {
        return m_atomic;
    }

    // state - whether the cache was changed since it was read or written;
    // and whether it may be behind its query: never read, or its query
    // changed since
    bool is_dirty() const noexcept
    {
        return m_dirty;
    }

    bool is_stale() const noexcept
    {
        return m_stale;
    }

    /**
     * @brief Reads the documents the query selects into the cache, replacing
     *        what it held, each beside its key.
     *
     * @return nothing; a connection failure when the table has no open
     *         connection; a query failure, with the layer's result, when the
     *         find fails (a filter or a sort in error).
     * @post On success the cache holds the documents, is neither dirty nor
     *       stale, and is what commit() compares with; on failure it is as
     *       it was.
     */
    D_NODISCARD DResult<void> refresh()
    {
        DResult<void> ready = validate_connected("refresh");

        // an open connection to read through
        if (!ready)
        {
            return ready;
        }

        storage_type                       documents;
        std::map<std::string, std::string> read;
        bool                               keyless = false;

        // a page of none is none, which MongoDB's limit of 0 is not
        if ( (!m_limit.has_value()) ||
             (*m_limit > 0u) )
        {
            DResult<DBufferedResultSet> found =
                m_connection->find_keyed(m_collection,
                                         m_filter,
                                         m_find_options());

            if (!found)
            {
                return internal::fail(std::move(found.error()));
            }

            ready = m_take(*found,
                           documents,
                           read,
                           keyless);

            if (!ready)
            {
                return ready;
            }
        }

        m_documents = std::move(documents);
        m_read      = std::move(read);
        m_keyless   = keyless;
        m_dirty     = false;
        m_stale     = false;

        return DResult<void>();
    }

    /**
     * @brief Writes the cache's changes to the collection, as the banner
     *        describes: the documents read and no longer held deleted, the
     *        changed ones replaced by their keys, the new ones inserted, in
     *        that order, as one bulk write.
     *
     * @return nothing; a connection failure when the table has no open
     *         connection; a query failure, D_DB_UNSUPPORTED, for documents
     *         read without an _id (a view's projection), and, on a deployment
     *         without transactions, unless set_atomic(false); D_DB_NOT_FOUND
     *         for a changed document another session deleted; and the
     *         server's code for a write it refused (11000 for a duplicate
     *         key, 66 for a replacement that changes the _id), the unit
     *         rolled back; a transaction failure when the unit cannot begin
     *         or end. The refusals but the last two come before anything is
     *         written.
     * @post On success the cache is not dirty, and is what the next commit()
     *       compares with; one that inserted documents is read again, to hold
     *       the _id each was given. On failure the database is as it was,
     *       save as the banner says, and the cache as it was.
     */
    D_NODISCARD DResult<void> commit()
    {
        DResult<void> ready = validate_connected("commit");

        // an open connection to write through
        if (!ready)
        {
            return ready;
        }

        std::string     operations;
        re_std::int64_t replaced = 0;
        re_std::int64_t inserted = 0;

        ready = m_plan(operations,
                       replaced,
                       inserted);

        if (!ready)
        {
            return ready;
        }

        // nothing to write
        if (operations.empty())
        {
            m_dirty = false;

            return DResult<void>();
        }

        ready = m_write(operations,
                        replaced);

        if (!ready)
        {
            return ready;
        }

        // the documents as the database now holds them
        if (inserted > 0)
        {
            return refresh();
        }

        m_settle();

        return DResult<void>();
    }

    /**
     * @brief Says whether the database has the collection, or a view of the
     *        name.
     *
     * @return whether it is there; a connection failure when the table has
     *         no open connection; a query failure, with the layer's result,
     *         when the database cannot tell.
     */
    D_NODISCARD DResult<bool> exists() const
    {
        DResult<void> ready = validate_connected("exists");

        // an open connection to ask
        if (!ready)
        {
            return internal::fail(std::move(ready.error()));
        }

        DResult<bool> found = m_connection->has_collection(m_collection);

        // a collection, or else a view
        if ( (!found) ||
             (*found) )
        {
            return found;
        }

        return m_connection->has_view(m_collection);
    }

    /**
     * @brief Counts the documents the filter selects in the database,
     *        without reading them.
     *
     * @return the count; 0 for a collection that is not there; a failure as
     *         exists()'.
     */
    D_NODISCARD DResult<re_std::int64_t> row_count_remote() const
    {
        DResult<void> ready = validate_connected("row_count_remote");

        // an open connection to ask
        if (!ready)
        {
            return internal::fail(std::move(ready.error()));
        }

        return m_connection->count_documents(m_collection,
                                             m_filter);
    }

    // the collection itself - creating it, with the create command's
    // options, one there a success with _if_not_exists; dropping it, its
    // indexes with it, the cache then holding nothing read; renaming it,
    // one there under the new name dropped first with _drop_target; and
    // deleting every document, its indexes kept, the cache emptied. Each
    // fails as exists() does, and as a query with the server's code when it
    // refuses
    D_NODISCARD DResult<void> create_table(
        bool               _if_not_exists = true,
        const std::string& _options       = ""
    )
    {
        DResult<void> ready = validate_connected("create_table");

        // an open connection
        if (!ready)
        {
            return ready;
        }

        return m_connection->create_collection(m_collection,
                                               _options,
                                               _if_not_exists);
    }

    D_NODISCARD DResult<void> drop_table(
        bool _if_exists = true
    )
    {
        DResult<void> done = validate_connected("drop_table");

        // an open connection, then the collection dropped
        if (done)
        {
            done = m_connection->drop_collection(m_collection,
                                                 _if_exists);
        }

        if (!done)
        {
            return done;
        }

        m_forget_read();
        m_documents.clear();
        m_dirty = false;

        return DResult<void>();
    }

    D_NODISCARD DResult<void> rename_table(
        const std::string& _new_name,
        bool               _drop_target = false
    )
    {
        DResult<void> done = validate_connected("rename_table");

        // an open connection, then the collection renamed
        if (done)
        {
            done = m_connection->rename_collection(m_collection,
                                                   _new_name,
                                                   _drop_target);
        }

        if (!done)
        {
            return done;
        }

        m_collection = _new_name;

        return DResult<void>();
    }

    D_NODISCARD DResult<void> truncate_table()
    {
        DResult<void> ready = validate_connected("truncate_table");

        // an open connection
        if (!ready)
        {
            return ready;
        }

        DResult<re_std::int64_t> deleted =
            m_connection->delete_many(m_collection,
                                      "");

        if (!deleted)
        {
            return internal::fail(std::move(deleted.error()));
        }

        m_documents.clear();
        m_read.clear();
        m_keyless = false;
        m_dirty   = false;

        return DResult<void>();
    }

private:
    // validate_connected - a connection failure unless the table is bound to
    // an open connection
    DResult<void> validate_connected(
        const char* _operation
    ) const
    {
        // a connection, and an open one
        if (!is_connected())
        {
            return internal::fail(DFailureKind::connection,
                                  0,
                                  std::string("DMongoTable::") + _operation +
                                      ": no open connection");
        }

        return DResult<void>();
    }

    // m_check_index - a position past the end breaks a precondition,
    // std::out_of_range
    void m_check_index(
        size_type   _index,
        const char* _operation
    ) const
    {
        // a document there
        if (_index >= m_documents.size())
        {
            internal::broken_precondition(
                DPrecondition::out_of_range,
                std::string("DMongoTable::") + _operation + ": no document " +
                std::to_string(_index));
        }

        return;
    }

    // m_find_options - refresh()'s options: the sort and the page
    std::string m_find_options() const
    {
        std::string options;

        // each member given, a comma between
        if (!m_sort.empty())
        {
            options += "\"sort\": " + m_sort;
        }

        if (m_offset.has_value())
        {
            options += (options.empty()) ? "" : ", ";
            options += "\"skip\": " + std::to_string(*m_offset);
        }

        if (m_limit.has_value())
        {
            options += (options.empty()) ? "" : ", ";
            options += "\"limit\": " + std::to_string(*m_limit);
        }

        return (options.empty()) ? options
                                 : "{" + options + "}";
    }

    // m_take - the documents a keyed find read, and each by its key; a
    // conversion failure for a cell that is no text
    static DResult<void> m_take(
        DBufferedResultSet&                 _found,
        storage_type&                       _documents,
        std::map<std::string, std::string>& _read,
        bool&                               _keyless
    )
    {
        // each row: the key, or none, and the document
        while (_found.next())
        {
            DMongoDocument                      read_one;
            DResult<std::optional<std::string>> key      =
                _found.get_string(static_cast<std::size_t>(0));
            DResult<std::optional<std::string>> document =
                _found.get_string(static_cast<std::size_t>(1));

            if (!key)
            {
                return internal::fail(std::move(key.error()));
            }

            if (!document)
            {
                return internal::fail(std::move(document.error()));
            }

            read_one.m_key      = std::move(*key);
            read_one.m_document = document->value_or(std::string());

            if (read_one.m_key.has_value())
            {
                _read[*read_one.m_key] = read_one.m_document;
            }
            else
            {
                _keyless = true;
            }

            _documents.push_back(std::move(read_one));
        }

        return DResult<void>();
    }

    /**
     * @brief Plans a commit: the writes, as a bulk write's models, in the
     *        order they go - deletes, replacements, inserts - and how many
     *        replace and insert.
     *
     * @param[out] _operations  the models, a JSON array; "" for none.
     * @param[out] _replaced    the replacements.
     * @param[out] _inserted    the inserts.
     * @return nothing; a query failure, D_DB_UNSUPPORTED, for documents read
     *         without an _id.
     */
    DResult<void> m_plan(
        std::string&     _operations,
        re_std::int64_t& _replaced,
        re_std::int64_t& _inserted
    ) const
    {
        std::set<std::string> held;
        std::string           replaces;
        std::string           inserts;

        // documents that cannot be written back
        if (m_keyless)
        {
            return internal::fail(DFailureKind::query,
                                  D_DB_UNSUPPORTED,
                                  "DMongoTable::commit: documents read "
                                  "without an _id cannot be written back");
        }

        // each document held: unchanged, changed, or new; a key is held
        // once, as refresh() read it
        for (const DMongoDocument& held_one : m_documents)
        {
            const auto read_one = (held_one.m_key.has_value())
                                      ? m_read.find(*held_one.m_key)
                                      : m_read.end();

            if (held_one.m_key.has_value())
            {
                held.insert(*held_one.m_key);
            }

            if (read_one == m_read.end())
            {
                m_add_model(inserts,
                            "{\"insertOne\": {\"document\": " +
                                held_one.m_document + "}}");
                ++_inserted;
            }
            else if (read_one->second != held_one.m_document)
            {
                m_add_model(replaces,
                            "{\"replaceOne\": {\"filter\": " +
                                *held_one.m_key + ", \"replacement\": " +
                                held_one.m_document + "}}");
                ++_replaced;
            }
        }

        // the documents read and no longer held, first
        for (const auto& read_one : m_read)
        {
            if (held.find(read_one.first) == held.end())
            {
                m_add_model(_operations,
                            "{\"deleteOne\": {\"filter\": " + read_one.first +
                                "}}");
            }
        }

        m_add_model(_operations,
                    replaces);
        m_add_model(_operations,
                    inserts);

        if (!_operations.empty())
        {
            _operations = "[" + _operations + "]";
        }

        return DResult<void>();
    }

    // m_add_model - a model, or models, after those before, a comma between
    static void m_add_model(
        std::string&       _models,
        const std::string& _model
    )
    {
        // nothing to add
        if (_model.empty())
        {
            return;
        }

        _models += (_models.empty()) ? "" : ", ";
        _models += _model;

        return;
    }

    /**
     * @brief Writes the models as one unit where the deployment can, as the
     *        banner says.
     *
     * @param[in] _operations  the models.
     * @param[in] _replaced    the replacements among them, each of which must
     *                         match its document.
     * @return nothing; a failure as commit()'s.
     */
    DResult<void> m_write(
        const std::string& _operations,
        re_std::int64_t    _replaced
    )
    {
        // inside the program's transaction, as part of it
        if (m_connection->in_transaction())
        {
            return m_send(_operations,
                          _replaced);
        }

        // without transactions, only where the table allows it
        if (!m_connection->supports_transactions())
        {
            if (m_atomic)
            {
                return internal::fail(DFailureKind::query,
                                      D_DB_UNSUPPORTED,
                                      "DMongoTable::commit: the deployment "
                                      "has no transactions, which a commit "
                                      "needs to write as one unit; "
                                      "set_atomic(false) writes without one");
            }

            return m_send(_operations,
                          _replaced);
        }

        DTransaction<DMongoConnection> unit(*m_connection);

        // a unit begun, or the failure to begin one
        if (!unit.result())
        {
            return unit.result();
        }

        DResult<void> sent = m_send(_operations,
                                    _replaced);

        // the writes undone as the guard goes, uncommitted
        if (!sent)
        {
            return sent;
        }

        return unit.commit();
    }

    // m_send - the bulk write, ordered; a query failure, D_DB_NOT_FOUND,
    // where a replacement found no document, another session having deleted
    // it
    DResult<void> m_send(
        const std::string& _operations,
        re_std::int64_t    _replaced
    )
    {
        DResult<DMongoWriteResult> written =
            m_connection->bulk_write(m_collection,
                                     _operations,
                                     true);

        if (!written)
        {
            return internal::fail(std::move(written.error()));
        }

        // a replacement that matched nothing
        if (written->m_matched < _replaced)
        {
            return internal::fail(DFailureKind::query,
                                  D_DB_NOT_FOUND,
                                  "DMongoTable::commit: " +
                                      std::to_string(_replaced -
                                                     written->m_matched) +
                                      " changed document(s) are no longer "
                                      "in the collection");
        }

        return DResult<void>();
    }

    // m_settle - the cache, written, as the documents read
    void m_settle()
    {
        std::map<std::string, std::string> read;

        // each document by its key
        for (const DMongoDocument& held_one : m_documents)
        {
            if (held_one.m_key.has_value())
            {
                read[*held_one.m_key] = held_one.m_document;
            }
        }

        m_read  = std::move(read);
        m_dirty = false;

        return;
    }

    // m_forget_read - the documents held no longer stand for any read: a
    // commit inserts each
    void m_forget_read() noexcept
    {
        for (DMongoDocument& held_one : m_documents)
        {
            held_one.m_key.reset();
        }

        m_read.clear();
        m_keyless = false;
        m_stale   = true;
        m_dirty   = ( (m_dirty) ||
                      (!m_documents.empty()) );

        return;
    }

    // m_reset_moved - the table moved from: bound to nothing, holding
    // nothing
    void m_reset_moved() noexcept
    {
        m_connection = nullptr;
        m_collection.clear();
        m_filter.clear();
        m_sort.clear();
        m_limit.reset();
        m_offset.reset();
        m_documents.clear();
        m_read.clear();
        m_atomic  = true;
        m_dirty   = false;
        m_stale   = true;
        m_keyless = false;

        return;
    }

    DMongoConnection*                  m_connection;
    std::string                        m_collection;
    std::string                        m_filter;
    std::string                        m_sort;
    std::optional<size_type>           m_limit;
    std::optional<size_type>           m_offset;
    bool                               m_atomic;
    bool                               m_dirty;
    bool                               m_stale;
    bool                               m_keyless;  // a document read had no
                                                   // _id
    storage_type                       m_documents;
    std::map<std::string, std::string> m_read;     // key: document, as read
};

NS_END  // mongodb
NS_END  // db
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER


#endif  // DJINTERP_DB_MONGODB_TABLE_HPP
