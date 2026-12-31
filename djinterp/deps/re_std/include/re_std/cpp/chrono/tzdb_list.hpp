/*******************************************************************************
* re_std [chrono]                                                  tzdb_list.hpp
*
* chrono::tzdb_list, and the functions that ask it:
*   The database is read when it is first asked for. reload_tzdb looks whether
* the system has got a newer one since, and puts it before the old one; what
* points into the old one stays good till erase_after takes that away.
*
*   SEVERAL THREADS may ask at once, and one of them may reload.
*
*   WHERE NO ZONES ARE FOUND there is UTC all the same, so that a zoned_time has
* its default zone; any other name is an error that says so. ./zone_files.hpp
* says where they are looked for.
*
*   THE LIST IS NEVER DESTROYED: an object with static storage may ask for a
* zone at the very end of a program.
*
*   C++20, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include ./time_zones.hpp for all of time zones, or this header for
* re_std::chrono::tzdb_list, get_tzdb_list, get_tzdb, locate_zone, current_zone,
* reload_tzdb and remote_version, part of re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/tzdb_list.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  READING A DATABASE
    ------------------
2.  TZDB_LIST
    ---------
3.  THE FUNCTIONS
    -------------
*/

#ifndef RE_STD_CHRONO_TZDB_LIST_HPP
#define RE_STD_CHRONO_TZDB_LIST_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./leap_second_table.hpp"                  // leap_second_table
#include "./tzdb.hpp"                               // tzdb
#include "./zone_files.hpp"                         // zone_read_list
#include "./zone_pointer.hpp"                       // zone_load, zone_replace
#include "../iterator/std_iterator_tags.hpp"        // std_forward_tag
#include "../memory/unique_ptr.hpp"                 // unique_ptr
#include "../string/string_typedefs.hpp"            // string
#include "../string_view/string_view_typedefs.hpp"  // string_view
#include "../utility/move.hpp"                      // move

// std
#include <cstddef>  // size_t, ptrdiff_t


namespace re_std
{

namespace chrono
{

namespace internal
{


//==============================================================================
// 1.  READING A DATABASE
//==============================================================================

    // zone_database
    //   struct: a tzdb, and the folder that its zones read their files from.
    struct zone_database
    {
        tzdb           database;
        zone_path      folder;
        zone_database* next;  // the one before it, or null
    };

    /**
     * @brief Makes the names of a system that has no zones.
     *
     * @return UTC, and its other names.
     */
    inline
    zone_list
    zone_builtin_list()
    {
        static const char* const names[] =
        {
            "Etc/UCT",
            "Etc/Universal",
            "Etc/Zulu",
            "UCT",
            "UTC",
            "Universal",
            "Zulu"
        };
        zone_list list;

        list.version = "none";
        list.zones.push_back("Etc/UTC");

        for (int i = 0; i < 7; ++i)
        {
            zone_alias alias;

            alias.name   = names[i];
            alias.target = "Etc/UTC";
            list.aliases.push_back(alias);
        }

        return list;
    }

    /**
     * @brief Reads the system's database, or makes one of UTC alone.
     *
     * @return It.
     */
    inline
    unique_ptr<zone_database>
    zone_read_database()
    {
        unique_ptr<zone_database> read(new zone_database());
        zone_list                 list;

        read->folder = internal::zone_find_folder();
        read->next   = nullptr;

        if (!internal::zone_read_list(read->folder, list))
        {
            list = internal::zone_builtin_list();
            read->folder.clear();
        }

        tzdb&                  database = read->database;
        const zone_path* const folder   = read->folder.empty() ? nullptr
                                                               : &read->folder;

        database.version = list.version;
        database.zones.reserve(list.zones.size());
        database.links.reserve(list.aliases.size());

        for (std::size_t i = 0; i < list.zones.size(); ++i)
        {
            database.zones.push_back(time_zone(list.zones[i],
                                               folder));
        }

        for (std::size_t i = 0; i < list.aliases.size(); ++i)
        {
            database.links.push_back(time_zone_link(list.aliases[i].name,
                                                    list.aliases[i].target));
        }

        for (int i = 0; i < leap_second_table::count; ++i)
        {
            database.leap_seconds.push_back(
                leap_second(leap_second_table::entry(i)));
        }

        return read;
    }

}  // internal


//==============================================================================
// 2.  TZDB_LIST
//==============================================================================

    // tzdb_list
    //   class: the databases that were read, the newest first.
    class tzdb_list
    {
    public:
        // const_iterator
        //   class: an iterator of the databases, from the newest on.
        class const_iterator
        {
        public:
            // iterator_category ... reference
            //   type: those of a forward iterator.
            typedef re_std::internal::std_forward_tag iterator_category;
            typedef tzdb                              value_type;
            typedef std::ptrdiff_t                    difference_type;
            typedef const tzdb*                       pointer;
            typedef const tzdb&                       reference;

            /**
             * @brief Makes one that is at the end.
             */
            const_iterator() RE_STD_NOEXCEPT
                : m_at(nullptr)
            {}

            /**
             * @brief Makes one that is at a database.
             *
             * @param[in] _at  it, or null for the end.
             */
            explicit
            const_iterator(
                const internal::zone_database* _at
            ) RE_STD_NOEXCEPT
                : m_at(_at)
            {}

            /**
             * @brief The database.
             *
             * @return It.
             */
            reference
            operator*() const RE_STD_NOEXCEPT
            {
                return m_at->database;
            }

            /**
             * @brief A pointer to the database.
             *
             * @return It.
             */
            pointer
            operator->() const RE_STD_NOEXCEPT
            {
                return &m_at->database;
            }

            /**
             * @brief Goes to the one that was read before.
             *
             * @return This iterator.
             */
            const_iterator&
            operator++() RE_STD_NOEXCEPT
            {
                m_at = m_at->next;

                return *this;
            }

            /**
             * @brief Goes to the one that was read before.
             *
             * @return The iterator it was.
             */
            const_iterator
            operator++(
                int
            ) RE_STD_NOEXCEPT
            {
                const const_iterator was = *this;

                ++*this;

                return was;
            }

            /**
             * @brief Whether two are at one place.
             *
             * @param[in] _lhs  the left one.
             * @param[in] _rhs  the right one.
             * @return Whether they are.
             */
            friend bool
            operator==(
                const const_iterator& _lhs,
                const const_iterator& _rhs
            ) RE_STD_NOEXCEPT
            {
                return (_lhs.m_at == _rhs.m_at);
            }

            /**
             * @brief Whether two are at two places.
             *
             * @param[in] _lhs  the left one.
             * @param[in] _rhs  the right one.
             * @return Whether they are.
             */
            friend bool
            operator!=(
                const const_iterator& _lhs,
                const const_iterator& _rhs
            ) RE_STD_NOEXCEPT
            {
                return (_lhs.m_at != _rhs.m_at);
            }

        private:
            friend class tzdb_list;

            const internal::zone_database* m_at;
        };

        /**
         * @brief Makes a list of one database.
         *
         * @param[in] _first  it.
         */
        explicit
        tzdb_list(
            unique_ptr<internal::zone_database> _first
        )
            : m_first(_first.release())
        {}

        tzdb_list(const tzdb_list&) = delete;
        tzdb_list& operator=(const tzdb_list&) = delete;

        /**
         * @brief Destroys the databases.
         */
        ~tzdb_list()
        {
            while (m_first != nullptr)
            {
                internal::zone_database* const next = m_first->next;

                delete m_first;
                m_first = next;
            }
        }

        /**
         * @brief The newest database.
         *
         * @return It.
         */
        const tzdb&
        front() const RE_STD_NOEXCEPT
        {
            return internal::zone_load(m_first)->database;
        }

        /**
         * @brief Takes away the database after one. What points into it is no
         *        longer good.
         *
         * @param[in] _at  where the one before it is.
         * @return Where the one after it is.
         */
        const_iterator
        erase_after(
            const_iterator _at
        )
        {
            internal::zone_database* const before =
                const_cast<internal::zone_database*>(_at.m_at);
            internal::zone_database* const erased = before->next;

            before->next = erased->next;
            delete erased;

            return const_iterator(before->next);
        }

        /**
         * @brief Where the newest database is.
         *
         * @return It.
         */
        const_iterator
        begin() const RE_STD_NOEXCEPT
        {
            return const_iterator(internal::zone_load(m_first));
        }

        /**
         * @brief The end.
         *
         * @return It.
         */
        const_iterator
        end() const RE_STD_NOEXCEPT
        {
            return const_iterator();
        }

        /**
         * @brief Where the newest database is.
         *
         * @return It.
         */
        const_iterator
        cbegin() const RE_STD_NOEXCEPT
        {
            return begin();
        }

        /**
         * @brief The end.
         *
         * @return It.
         */
        const_iterator
        cend() const RE_STD_NOEXCEPT
        {
            return end();
        }

        /**
         * @brief Puts a database before all others, unless another thread has
         *        put the same one there. reload_tzdb does it, and not a
         *        program.
         *
         * @param[in] _new  it.
         */
        void
        push_front(
            unique_ptr<internal::zone_database> _new
        )
        {
            for (;;)
            {
                internal::zone_database* const first =
                    internal::zone_load(m_first);
                const string&                  version = _new->database.version;

                if (first->database.version.compare(version) == 0)
                {
                    return;
                }

                _new->next = first;

                if (internal::zone_replace(m_first, first, _new.get()))
                {
                    _new.release();

                    return;
                }
            }

            return;
        }

    private:
        internal::zone_database* m_first;
    };


//==============================================================================
// 3.  THE FUNCTIONS
//==============================================================================

    /**
     * @brief The databases that this program has read. The first call reads
     *        one.
     *
     * @return They.
     */
    inline
    tzdb_list&
    get_tzdb_list()
    {
        static tzdb_list* const list =
            new tzdb_list(internal::zone_read_database());

        return *list;
    }

    /**
     * @brief The newest database.
     *
     * @return It.
     */
    inline
    const tzdb&
    get_tzdb()
    {
        return chrono::get_tzdb_list().front();
    }

    /**
     * @brief Finds a zone by its name, or by another name of it.
     *
     * @param[in] _name  the name.
     * @return The zone; never null.
     * @throws runtime_error when there is no such zone.
     */
    inline
    const time_zone*
    locate_zone(
        string_view _name
    )
    {
        return chrono::get_tzdb().locate_zone(_name);
    }

    /**
     * @brief Finds the computer's own zone.
     *
     * @return It.
     */
    inline
    const time_zone*
    current_zone()
    {
        return chrono::get_tzdb().current_zone();
    }

    /**
     * @brief The version of the database that the system has now.
     *
     * @return It: 2026f; or nothing where the system does not say.
     */
    inline
    string
    remote_version()
    {
        const internal::zone_path folder = internal::zone_find_folder();

        return folder.empty() ? string("none")
                              : internal::zone_version(folder);
    }

    /**
     * @brief Reads the system's database again if that has another version by
     *        now.
     *
     * @return The newest database.
     */
    inline
    const tzdb&
    reload_tzdb()
    {
        tzdb_list& list = chrono::get_tzdb_list();

        if (chrono::remote_version().compare(list.front().version) != 0)
        {
            unique_ptr<internal::zone_database> read =
                internal::zone_read_database();

            // zones that are gone are no reason to drop those that are here
            if (!read->folder.empty())
            {
                list.push_front(re_std::move(read));
            }
        }

        return list.front();
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_TZDB_LIST_HPP
