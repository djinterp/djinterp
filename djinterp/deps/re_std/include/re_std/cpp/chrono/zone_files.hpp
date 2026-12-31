/*******************************************************************************
* re_std [chrono]                                                 zone_files.hpp
*
* Where the time zones come from:
*   A folder of compiled zone files, one a zone: America/New_York is a file of a
* folder of a folder. Every Unix keeps one, and zic writes one.
*
*   THE FOLDER IS THE FIRST that is there of: the one that the environment's
* TZDIR names; RE_STD_ZONEINFO_DIR, if the program is built with that; and
* /usr/share/zoneinfo and three others that systems have. On Windows, which has
* none, it is the folder zoneinfo beside the program: a copy of the one in
* Python's package tzdata does.
*
*   THE NAMES ARE READ from the file tzdata.zi in it, which tells a zone from
* another name of one, and has the version. Where that is missing, as on macOS,
* the folder is walked, and every zone file in it is a zone. On Windows
* tzdata.zi has to be there.
*
*   IN A PROGRAM THAT RUNS WITH ANOTHER USER'S RIGHTS TZDIR has no say, where
* the C library can tell.
*
* HOW TO USE
* ----------
*   A header of re_std's <chrono> includes this one; a program has no need to.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   RE_STD_ZONEINFO_DIR: a string literal, the path of a folder of zone files
* that is looked at after TZDIR. Undefined, there is none.
*
*   RE_STD_HAS_POSIX_FOLDERS: 1 where folders can be walked and links read as
* POSIX has it, and 0 where they cannot. It is found out; a system that is taken
* for the wrong one can be told.
*
*   Both have to be the same in every file of a program.
*
*
* requires:  C++11 <--> C++26
* path:      /include/re_std/cpp/chrono/zone_files.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FILES
    -----
2.  THE FOLDER
    ----------
3.  THE NAMES
    ---------
4.  THE COMPUTER'S OWN ZONE
    -----------------------
*/

#ifndef RE_STD_CHRONO_ZONE_FILES_HPP
#define RE_STD_CHRONO_ZONE_FILES_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../algorithm/sort.hpp"                    // sort
#include "../string/string_typedefs.hpp"            // string
#include "../string_view/string_view_typedefs.hpp"  // string_view
#include "../vector/vector.hpp"                     // vector
#include "./windows_zones.hpp"                      // windows_zone_name

// std
#include <cstddef>  // size_t
#include <cstdio>   // fopen, fread, fclose, ferror
#include <cstdlib>  // getenv


// RE_STD_HAS_POSIX_FOLDERS
//   constant: whether folders can be walked and links read as POSIX has it.
#ifndef RE_STD_HAS_POSIX_FOLDERS
    #if ( defined(__unix__) || defined(__unix) || defined(__APPLE__) ||       \
          defined(__HAIKU__) )
        #define RE_STD_HAS_POSIX_FOLDERS 1
    #else
        #define RE_STD_HAS_POSIX_FOLDERS 0
    #endif
#endif  // RE_STD_HAS_POSIX_FOLDERS

#if RE_STD_HAS_POSIX_FOLDERS
    // std
    #include <dirent.h>  // opendir, readdir, closedir
    #include <unistd.h>  // readlink
#endif

#if defined(_WIN32)
    // std
    #include <wchar.h>  // _wfopen, _wgetenv

    // GetDynamicTimeZoneInformation, GetModuleFileNameW
    //   function: the system's, as windows.h declares them. That header is not
    // included for them: it brings a thousand macros into every program.
    struct _TIME_DYNAMIC_ZONE_INFORMATION;
    struct HINSTANCE__;

    extern "C"
    {
        __declspec(dllimport) unsigned long __stdcall
        GetDynamicTimeZoneInformation(struct _TIME_DYNAMIC_ZONE_INFORMATION*);
        __declspec(dllimport) unsigned long __stdcall
        GetModuleFileNameW(struct HINSTANCE__*,
                           wchar_t*,
                           unsigned long);
    }
#endif

namespace re_std
{

namespace chrono
{

namespace internal
{


//==============================================================================
// 1.  FILES
//==============================================================================

    // zone_path
    //   type: the path of a file, in the characters that the system takes.
    #if defined(_WIN32)
        typedef wstring zone_path;
    #else
        typedef string zone_path;
    #endif

    // zone_file
    //   class: an open file, closed at its end.
    class zone_file
    {
    public:
        /**
         * @brief Opens a file.
         *
         * @param[in] _path  its path.
         */
        explicit
        zone_file(
            const zone_path& _path
        )
            : m_file(nullptr)
        {
            #if defined(_MSC_VER)
                if (::_wfopen_s(&m_file, _path.c_str(), L"rb") != 0)
                {
                    m_file = nullptr;
                }
            #elif defined(_WIN32)
                m_file = ::_wfopen(_path.c_str(),
                                   L"rb");
            #else
                m_file = std::fopen(_path.c_str(),
                                    "rb");
            #endif
        }

        zone_file(const zone_file&) = delete;
        zone_file& operator=(const zone_file&) = delete;

        /**
         * @brief Closes it.
         */
        ~zone_file()
        {
            if (m_file != nullptr)
            {
                std::fclose(m_file);
            }
        }

        /**
         * @brief Reads from its beginning.
         *
         * @param[in]  _most   the bytes to read at most.
         * @param[out] _bytes  what was read.
         * @return false when there is no such file.
         */
        bool
        read(
            std::size_t _most,
            string&     _bytes
        )
        {
            _bytes.clear();

            if (m_file == nullptr)
            {
                return false;
            }

            char        room[1024];
            std::size_t size = 0;

            do
            {
                const std::size_t left = _most - _bytes.size();

                size = std::fread(room,
                                  1,
                                  (left < sizeof(room)) ? left : sizeof(room),
                                  m_file);
                _bytes.append(room,
                              size);
            }
            while ( (size != 0) &&
                    (_bytes.size() < _most) );

            // a folder can be opened on some systems, and not read
            return (std::ferror(m_file) == 0);
        }

    private:
        std::FILE* m_file;
    };

    /**
     * @brief Adds a name to a path.
     *
     * @param[in] _folder  the path of a folder.
     * @param[in] _name    the name of a file in it, with / between folders.
     * @return The path of the file.
     */
    inline
    zone_path
    zone_join(
        const zone_path& _folder,
        string_view      _name
    )
    {
        zone_path path = _folder;

        #if defined(_WIN32)
            path.push_back(L'\\');

            for (std::size_t i = 0; i < _name.size(); ++i)
            {
                path.push_back((_name[i] == '/')
                                   ? L'\\'
                                   : static_cast<wchar_t>(
                                         static_cast<unsigned char>(_name[i])));
            }
        #else
            path.push_back('/');
            path.append(_name.data(),
                        _name.size());
        #endif

        return path;
    }

    /**
     * @brief Whether a file is a zone file.
     *
     * @param[in] _path  its path.
     * @return Whether it begins as one.
     */
    inline
    bool
    zone_is_file(
        const zone_path& _path
    )
    {
        string bytes;

        return ( (zone_file(_path).read(4, bytes)) &&
                 (bytes.compare("TZif") == 0) );
    }


//==============================================================================
// 2.  THE FOLDER
//==============================================================================

    /**
     * @brief Reads a variable of the environment.
     *
     * @param[in]  _name   its name.
     * @param[out] _value  what it says.
     * @return false when it is not set.
     */
    inline
    bool
    zone_ask_environment(
        const char* _name,
        zone_path&  _value
    )
    {
        #if defined(_WIN32)
            wchar_t name[16] = {};

            for (std::size_t i = 0; ( (i < 15) && (_name[i] != '\0') ); ++i)
            {
                name[i] = static_cast<wchar_t>(_name[i]);
            }

            #if defined(_MSC_VER)
                wchar_t*    value = nullptr;
                std::size_t size  = 0;

                if ( (::_wdupenv_s(&value, &size, name) != 0) ||
                     (value == nullptr) )
                {
                    return false;
                }

                _value = value;
                std::free(value);
            #else
                const wchar_t* const value = ::_wgetenv(name);

                if (value == nullptr)
                {
                    return false;
                }

                _value = value;
            #endif
        #else
            // a program with another user's rights is not to read what this one
            // names
            #if ( defined(__GLIBC__) && defined(_GNU_SOURCE) )
                const char* const value = ::secure_getenv(_name);
            #else
                const char* const value = std::getenv(_name);
            #endif

            if (value == nullptr)
            {
                return false;
            }

            _value = value;
        #endif

        return true;
    }

    /**
     * @brief Whether zones are in a folder.
     *
     * @param[in] _path  its path.
     * @return Whether they are.
     */
    inline
    bool
    zone_is_folder(
        const zone_path& _path
    )
    {
        string bytes;

        if (_path.empty())
        {
            return false;
        }

        if (zone_file(internal::zone_join(_path, "tzdata.zi")).read(1, bytes))
        {
            return true;
        }

        return ( (internal::zone_is_file(internal::zone_join(_path, "UTC"))) ||
                 (internal::zone_is_file(internal::zone_join(_path,
                                                             "Etc/UTC"))) );
    }

    #if defined(_WIN32)

        /**
         * @brief The folder zoneinfo beside the program.
         *
         * @return Its path, or none.
         */
        inline
        zone_path
        zone_program_folder()
        {
            wchar_t             room[1024];
            const unsigned long size = ::GetModuleFileNameW(nullptr,
                                                            room,
                                                            1024);
            zone_path           path;

            if ( (size == 0) ||
                 (size == 1024) )
            {
                return path;
            }

            path.assign(room,
                        size);
            path.erase(path.find_last_of(L"\\/") + 1);
            path.append(L"zoneinfo");

            return path;
        }

    #endif  // _WIN32

    /**
     * @brief Finds the folder that the zones are in.
     *
     * @return Its path, or an empty one.
     */
    inline
    zone_path
    zone_find_folder()
    {
        zone_path path;

        if ( (internal::zone_ask_environment("TZDIR", path)) &&
             (internal::zone_is_folder(path)) )
        {
            return path;
        }

        #if defined(RE_STD_ZONEINFO_DIR)
        {
            const string_view named = RE_STD_ZONEINFO_DIR;

            path.assign(named.begin(),
                        named.end());

            if (internal::zone_is_folder(path))
            {
                return path;
            }
        }
        #endif

        #if defined(_WIN32)
            path = internal::zone_program_folder();

            if (internal::zone_is_folder(path))
            {
                return path;
            }
        #else
            // Linux, the BSDs and macOS; old ones; Solaris; and NixOS
            static const char* const folders[] =
            {
                "/usr/share/zoneinfo",
                "/usr/lib/zoneinfo",
                "/usr/share/lib/zoneinfo",
                "/etc/zoneinfo"
            };

            for (int i = 0; i < 4; ++i)
            {
                path = folders[i];

                if (internal::zone_is_folder(path))
                {
                    return path;
                }
            }
        #endif

        return zone_path();
    }


//==============================================================================
// 3.  THE NAMES
//==============================================================================

    // zone_alias
    //   struct: another name of a zone.
    struct zone_alias
    {
        string name;
        string target;
    };

    // zone_list
    //   struct: what zones there are.
    struct zone_list
    {
        string             version;  // of the database, or nothing
        vector<string>     zones;
        vector<zone_alias> aliases;
    };

    // zone_before
    //   struct: the order of names.
    struct zone_before
    {
        bool
        operator()(
            const string& _left,
            const string& _right
        ) const
        {
            return (_left.compare(_right) < 0);
        }

        bool
        operator()(
            const zone_alias& _left,
            const zone_alias& _right
        ) const
        {
            return (_left.name.compare(_right.name) < 0);
        }
    };

    /**
     * @brief Reads a word of a line.
     *
     * @param[in]     _text  the text.
     * @param[in,out] _at    where the line is read; and then what is after the
     *                       word.
     * @return The word, or nothing at the end of the line.
     */
    inline
    string
    zone_read_word(
        const string& _text,
        std::size_t&  _at
    )
    {
        while ( (_at < _text.size()) &&
                ( (_text[_at] == ' ') || (_text[_at] == '\t') ) )
        {
            ++_at;
        }

        const std::size_t begin = _at;

        while ( (_at < _text.size())  &&
                (_text[_at] != ' ')   &&
                (_text[_at] != '\t')  &&
                (_text[_at] != '\r')  &&
                (_text[_at] != '\n') )
        {
            ++_at;
        }

        return string(_text.data() + begin,
                      _at - begin);
    }

    /**
     * @brief Whether a name can be that of a zone, and is no way out of its
     *        folder.
     *
     * @param[in] _name  the name.
     * @return Whether it can be one.
     */
    inline
    bool
    zone_is_name(
        const string& _name
    )
    {
        return ( (!_name.empty())                    &&
                 (_name[0] != '/')                   &&
                 (_name.find("..") == string::npos)  &&
                 (_name.find('\\') == string::npos) );
    }

    /**
     * @brief Finds a zone by its name.
     *
     * @param[in] _zones  the names, in their order.
     * @param[in] _name   the name.
     * @return Whether there is one.
     */
    inline
    bool
    zone_has(
        const vector<string>& _zones,
        const string&         _name
    )
    {
        std::size_t first = 0;
        std::size_t last  = _zones.size();

        while (first != last)
        {
            const std::size_t middle = first + ((last - first) / 2);

            if (_zones[middle].compare(_name) < 0)
            {
                first = middle + 1;
            }
            else
            {
                last = middle;
            }
        }

        return ( (first != _zones.size()) &&
                 (_zones[first].compare(_name) == 0) );
    }

    /**
     * @brief Reads the names from the text of tzdata.zi.
     *
     * @param[in]     _text  the text.
     * @param[in,out] _list  what they are added to.
     */
    inline
    void
    zone_read_names(
        const string& _text,
        zone_list&    _list
    )
    {
        const string version("# version ");

        for (std::size_t at = 0; at < _text.size(); )
        {
            // Z a zone, and what it did; L a zone, and another name of it
            if (_text.compare(at, version.size(), version) == 0)
            {
                at           += version.size();
                _list.version = internal::zone_read_word(_text,
                                                         at);
            }
            else if (_text[at] == 'Z')
            {
                internal::zone_read_word(_text,
                                         at);

                const string name = internal::zone_read_word(_text,
                                                             at);

                if (internal::zone_is_name(name))
                {
                    _list.zones.push_back(name);
                }
            }
            else if (_text[at] == 'L')
            {
                internal::zone_read_word(_text,
                                         at);

                zone_alias alias;

                alias.target = internal::zone_read_word(_text,
                                                        at);
                alias.name   = internal::zone_read_word(_text,
                                                        at);

                if (!alias.name.empty())
                {
                    _list.aliases.push_back(alias);
                }
            }

            at = _text.find('\n',
                            at);

            if (at == string::npos)
            {
                break;
            }

            ++at;
        }

        return;
    }

    /**
     * @brief Puts the names in their order, and drops another name of what is
     *        no zone.
     *
     * @param[in,out] _list  the names.
     */
    inline
    void
    zone_sort_names(
        zone_list& _list
    )
    {
        re_std::sort(_list.zones.begin(),
                     _list.zones.end(),
                     zone_before());
        re_std::sort(_list.aliases.begin(),
                     _list.aliases.end(),
                     zone_before());

        vector<zone_alias> aliases;

        for (std::size_t i = 0; i < _list.aliases.size(); ++i)
        {
            zone_alias alias = _list.aliases[i];

            // another name may be one of another name
            for (int step = 0; step < 4; ++step)
            {
                if (internal::zone_has(_list.zones, alias.target))
                {
                    aliases.push_back(alias);

                    break;
                }

                for (std::size_t j = 0; j < _list.aliases.size(); ++j)
                {
                    if (_list.aliases[j].name.compare(alias.target) == 0)
                    {
                        alias.target = _list.aliases[j].target;

                        break;
                    }
                }
            }
        }

        _list.aliases.swap(aliases);

        return;
    }

    #if RE_STD_HAS_POSIX_FOLDERS

        /**
         * @brief Finds the zone files in a folder and in those in it.
         *
         * @param[in]     _folder  the path of the folder.
         * @param[in]     _prefix  the names of the folders down to it.
         * @param[in]     _depth   how many they are.
         * @param[in,out] _zones   what their names are added to.
         */
        inline
        void
        zone_walk(
            const zone_path& _folder,
            const string&    _prefix,
            int              _depth,
            vector<string>&  _zones
        )
        {
            ::DIR* const folder = ::opendir(_folder.c_str());

            if (folder == nullptr)
            {
                return;
            }

            // what is thrown here is thrown on when the folder is closed
            struct closer
            {
                ::DIR* folder;

                ~closer()
                {
                    ::closedir(folder);
                }
            };

            const closer close = { folder };

            for (const ::dirent* entry = ::readdir(close.folder);
                 entry != nullptr;
                 entry = ::readdir(close.folder))
            {
                const string name(entry->d_name);

                // posix/ and right/ have every zone again, with leap seconds or
                // without; and two files are links to one
                if ( (name[0] == '.')                              ||
                     ( (_depth == 0) &&
                       ( (name.compare("posix") == 0)       ||
                         (name.compare("right") == 0)       ||
                         (name.compare("posixrules") == 0)  ||
                         (name.compare("localtime") == 0) ) ) )
                {
                    continue;
                }

                const zone_path path = internal::zone_join(_folder,
                                                           name);
                string          zone = _prefix;

                zone.append(name);

                if (internal::zone_is_file(path))
                {
                    _zones.push_back(zone);
                }
                else if (_depth < 3)
                {
                    zone.push_back('/');
                    internal::zone_walk(path,
                                        zone,
                                        _depth + 1,
                                        _zones);
                }
            }

            return;
        }

    #endif  // RE_STD_HAS_POSIX_FOLDERS

    /**
     * @brief The version of the database in a folder.
     *
     * @param[in] _folder  the path of the folder.
     * @return It, or nothing where the folder does not say.
     */
    inline
    string
    zone_version(
        const zone_path& _folder
    )
    {
        string    text;
        zone_list list;

        // it is the first line of the one file, and all of the other
        if (zone_file(internal::zone_join(_folder, "tzdata.zi")).read(64, text))
        {
            internal::zone_read_names(text,
                                      list);
        }
        else if (zone_file(internal::zone_join(_folder, "+VERSION"))
                     .read(64, text))
        {
            std::size_t at = 0;

            list.version = internal::zone_read_word(text,
                                                    at);
        }

        return list.version;
    }

    /**
     * @brief Finds out what zones there are.
     *
     * @param[in]  _folder  the path of the folder; an empty one for none.
     * @param[out] _list    the zones.
     * @return false when there are none.
     */
    inline
    bool
    zone_read_list(
        const zone_path& _folder,
        zone_list&       _list
    )
    {
        string text;

        _list = zone_list();

        if (_folder.empty())
        {
            return false;
        }

        if (zone_file(internal::zone_join(_folder, "tzdata.zi"))
                .read(4194304, text))
        {
            internal::zone_read_names(text,
                                      _list);
        }
        #if RE_STD_HAS_POSIX_FOLDERS
            else
            {
                internal::zone_walk(_folder,
                                    string(),
                                    0,
                                    _list.zones);
                _list.version = internal::zone_version(_folder);
            }
        #endif

        internal::zone_sort_names(_list);

        return !_list.zones.empty();
    }


//==============================================================================
// 4.  THE COMPUTER'S OWN ZONE
//==============================================================================

    /**
     * @brief The name of a zone in the path of its file.
     *
     * @param[in] _path  the path, or a name.
     * @return The name.
     */
    inline
    string
    zone_name_in(
        const string& _path
    )
    {
        const string      folder("zoneinfo/");
        const std::size_t at = _path.rfind(folder);
        string            name =
            (at == string::npos) ? _path
                                 : string(_path.data() + at + folder.size(),
                                          _path.size() - at - folder.size());

        if ( (name.compare(0, 6, "posix/") == 0) ||
             (name.compare(0, 6, "right/") == 0) )
        {
            name.erase(0, 6);
        }

        return name;
    }

    /**
     * @brief What the computer says that its zone is, in all the places where
     *        it may.
     *
     * @param[in,out] _names  what the names are added to, the likeliest first.
     */
    inline
    void
    zone_ask_computer(
        vector<string>& _names
    )
    {
        zone_path said;

        // a program may be told another zone than the computer has. :NAME is
        // the same as NAME, and nothing is UTC.
        if (internal::zone_ask_environment("TZ", said))
        {
            string name;

            for (std::size_t i = 0; i < said.size(); ++i)
            {
                name.push_back(static_cast<char>(said[i]));
            }

            if ( (!name.empty()) &&
                 (name[0] == ':') )
            {
                name.erase(0, 1);
            }

            _names.push_back(name.empty() ? string("UTC")
                                          : internal::zone_name_in(name));
        }

        #if defined(_WIN32)
            // zone_information
            //   struct: windows.h's DYNAMIC_TIME_ZONE_INFORMATION.
            struct zone_information
            {
                long           bias;
                wchar_t        standard[32];
                unsigned short standard_from[8];
                long           standard_bias;
                wchar_t        daylight[32];
                unsigned short daylight_from[8];
                long           daylight_bias;
                wchar_t        key[128];
                unsigned char  is_fixed;
            };

            zone_information information = zone_information();

            ::GetDynamicTimeZoneInformation(
                reinterpret_cast<struct _TIME_DYNAMIC_ZONE_INFORMATION*>(
                    &information));

            const char* const zone =
                internal::windows_zone_name(information.key);

            if (zone != nullptr)
            {
                _names.push_back(string(zone));
            }
        #else
            #if RE_STD_HAS_POSIX_FOLDERS
                // a link into the folder of the zones, as a rule
                char       room[1024];
                const long size = static_cast<long>(
                    ::readlink("/etc/localtime", room, sizeof(room)));

                if ( (size > 0) &&
                     (size < static_cast<long>(sizeof(room))) )
                {
                    _names.push_back(internal::zone_name_in(
                        string(room, static_cast<std::size_t>(size))));
                }
            #endif

            // Debian's file, FreeBSD's, and an old one of Red Hat's
            static const char* const files[] =
            {
                "/etc/timezone",
                "/var/db/zoneinfo",
                "/etc/sysconfig/clock"
            };

            for (int i = 0; i < 3; ++i)
            {
                string      text;
                std::size_t at = 0;

                if (!zone_file(files[i]).read(4096, text))
                {
                    continue;
                }

                // ZONE="America/New_York"
                if (i == 2)
                {
                    at = text.find("ZONE=");

                    if (at == string::npos)
                    {
                        continue;
                    }

                    at  += 5;
                    text = string(text.data() + at,
                                  text.size() - at);
                    at   = 0;

                    for (std::size_t j = text.find('"');
                         j != string::npos;
                         j = text.find('"'))
                    {
                        text[j] = ' ';
                    }
                }

                _names.push_back(internal::zone_read_word(text,
                                                          at));
            }
        #endif

        return;
    }

}  // internal

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_ZONE_FILES_HPP
