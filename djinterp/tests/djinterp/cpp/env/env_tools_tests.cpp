/*******************************************************************************
* djinterp [env]                                             env_tools_tests.cpp
*
*   What env finds out while the program runs. PATH is pointed at directories
* the test makes, and d_env_archive_has_tool is asked for what is in them, what
* isn't, and what only looks like a program. The names of the archive backends,
* and what the archive and curses modules say of themselves, are held to the
* macros the build was given.
*   In DTest's C face, built at C++17 and C++23.
*
*
* requires:  C++17 <--> C++26
* path:      /tests/djinterp/cpp/env/env_tools_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

// std
#include <cstddef>       // std::size_t
#include <cstdio>        // std::fflush, std::fread, std::rewind
#include <cstdlib>       // std::free
#include <filesystem>    // std::filesystem
#include <fstream>       // std::ofstream
#include <random>        // std::random_device
#include <set>           // std::set
#include <string>        // std::string, std::to_string
#include <system_error>  // std::error_code
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/c/dstdlib.h"       // d_getenv_dup, d_setenv
#include "../../../../inc/djinterp/c/filesys/file_desc.h"  // d_file_dup2_fd
#include "../../../../inc/djinterp/c/filesys/file_temp.h"  // d_file_temp_stream
#include "../../../../inc/djinterp/env/ui/env_curses.h"
#include "../../../../inc/djinterp/env/util/archive/env_archive.h"
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


NS_DJINTERP
NS_TESTING

namespace
{
    namespace fs = std::filesystem;

    // NAME
    //   constant: a program no machine has on its PATH.
    constexpr const char* NAME = "djinterp-no-such-tool";

    // WINDOWS
    //   constant: a file there needs no permission to be run.
#if D_ENV_IS_OS_WINDOWS(D_ENV_OS_ID)
    constexpr bool WINDOWS   = true;
    constexpr char SEPARATOR = ';';
#else
    constexpr bool WINDOWS   = false;
    constexpr char SEPARATOR = ':';
#endif

    // DPlace
    //   struct: a directory of the test's own, gone when the test is.
    struct DPlace
    {
        fs::path root;

        DPlace()
            : root(fs::temp_directory_path() /
                   ("djinterp_env_tools_" +
                    std::to_string(std::random_device{}())))
        {
            fs::create_directories(root);
        }

        ~DPlace()
        {
            std::error_code ignored;

            fs::remove_all(root, ignored);
        }

        DPlace(const DPlace&) = delete;
        DPlace& operator=(const DPlace&) = delete;

        // directory
        //   method: a directory in the place.
        std::string
        directory(
            const std::string& _name
        ) const
        {
            fs::create_directories(root / _name);

            return (root / _name).string();
        }

        // file
        //   method: a file in the place, one that can be run or one that can't.
        std::string
        file(
            const std::string& _name,
            bool               _runs
        ) const
        {
            std::ofstream(root / _name) << "#!/bin/sh\n";
            fs::permissions(root / _name,
                            (_runs) ? fs::perms::owner_all
                                    : (fs::perms::owner_read |
                                       fs::perms::owner_write));

            return (root / _name).string();
        }
    };

    // DPath
    //   struct: the PATH there was, put back when the test is over.
    struct DPath
    {
        char* before;

        DPath()
            : before(D_NULLPTR)
        {
            (void)d_getenv_dup("PATH", &before);
        }

        ~DPath()
        {
            if (before != D_NULLPTR)
            {
                (void)d_setenv("PATH", before);
                std::free(before);
            }
        }

        DPath(const DPath&) = delete;
        DPath& operator=(const DPath&) = delete;
    };

    // finds
    //   function: whether NAME is found when PATH is this.
    bool
    finds(
        const std::string& _path
    )
    {
        return (d_setenv("PATH", _path.c_str()) == 0) &&
               (d_env_archive_has_tool(NAME) == 1);
    }

    // printed
    //   function: what a call writes to the standard output. False where the
    // system has no descriptors to turn it with.
    bool
    printed(
        void         (*_call)(void),
        std::string&   _text
    )
    {
        std::FILE* const file = d_file_temp_stream();
        const int        out  = d_file_descriptor_stream(stdout);

        std::fflush(stdout);

        const int kept = d_file_dup_fd(out);

        if ( (file == D_NULLPTR) ||
             (kept < 0) )
        {
            return false;
        }

        const bool turned =
            (d_file_dup2_fd(d_file_descriptor_stream(file), out) == out);

        _call();
        std::fflush(stdout);
        (void)d_file_dup2_fd(kept, out);
        (void)d_file_close_fd(kept);
        std::rewind(file);
        _text.clear();

        char        part[256];
        std::size_t count = 0u;

        while ((count = std::fread(part, 1u, sizeof(part), file)) > 0u)
        {
            _text.append(part, count);
        }

        std::fclose(file);

        return turned;
    }

    // says
    //   function: whether a text has a line, whole.
    bool
    says(
        const std::string& _text,
        const std::string& _line
    )
    {
        return ("\n" + _text).find("\n" + _line + "\n") != std::string::npos;
    }

    // able
    //   function: a line of the archive module's matrix.
    std::string
    able(
        const char* _format,
        int         _reads,
        int         _writes
    )
    {
        return std::string("  ") + _format + ": read=" +
               std::to_string(_reads) + " write=" + std::to_string(_writes);
    }
}


//==============================================================================
// 1.  PROGRAMS
//==============================================================================

// tests_env_tools_named
//   case: a name with a separator in it is the path of a program, whatever PATH
// says.
static
bool
tests_env_tools_named()
{
    const DPlace      place;
    const DPath       kept;
    const std::string runs  = place.file("runs", true);
    const std::string rests = place.file("rests", false);

    D_TEST_REQUIRE(d_setenv("PATH", "") == 0);
    D_TEST_REQUIRE(d_env_archive_has_tool(runs.c_str()) == 1);
    D_TEST_REQUIRE((d_env_archive_has_tool(rests.c_str()) == 1) == WINDOWS);
    D_TEST_REQUIRE(d_env_archive_has_tool(
                       (runs + "-not").c_str()) == 0);
    D_TEST_REQUIRE(d_env_archive_has_tool(
                       place.directory("room").c_str()) == 0);

    D_TEST_REQUIRE(d_env_archive_has_tool(D_NULLPTR) == 0);
    D_TEST_REQUIRE(d_env_archive_has_tool("") == 0);

    return true;
}

// tests_env_tools_path
//   case: a bare name is looked for in every directory of PATH.
static
bool
tests_env_tools_path()
{
    const DPlace      place;
    const DPath       kept;
    const std::string empty = place.directory("empty");
    const std::string has   = place.directory("has");
    const std::string rests = place.directory("rests");
    const std::string room  = place.directory("room");
    const std::string gone  = (place.root / "gone").string();

    place.file(std::string("has/") + NAME, true);
    place.file(std::string("rests/") + NAME, false);
    place.directory(std::string("room/") + NAME);

    // the first, the last, one between, and beside entries with nothing in them
    D_TEST_REQUIRE(finds(has));
    D_TEST_REQUIRE(finds(has + SEPARATOR + empty));
    D_TEST_REQUIRE(finds(empty + SEPARATOR + has));
    D_TEST_REQUIRE(finds(empty + SEPARATOR + has + SEPARATOR + gone));
    D_TEST_REQUIRE(finds(gone + SEPARATOR + SEPARATOR + has + SEPARATOR));
    D_TEST_REQUIRE(finds(SEPARATOR + has));

    // nowhere
    D_TEST_REQUIRE(!finds(empty));
    D_TEST_REQUIRE(!finds(empty + SEPARATOR + gone));
    D_TEST_REQUIRE(!finds(std::string(3u, SEPARATOR)));
    D_TEST_REQUIRE(!finds(""));

    // a file that can't be run isn't it, and the search goes on past it
    D_TEST_REQUIRE(finds(rests) == WINDOWS);
    D_TEST_REQUIRE(finds(rests + SEPARATOR + has));

    // nor is a directory of that name
    D_TEST_REQUIRE(!finds(room));
    D_TEST_REQUIRE(finds(room + SEPARATOR + has));

    // without a PATH there is nowhere to look
    D_TEST_REQUIRE(finds(has));
    D_TEST_REQUIRE(d_unsetenv("PATH") == 0);
    D_TEST_REQUIRE(d_env_archive_has_tool(NAME) == 0);

    return true;
}

// tests_env_tools_long
//   case: an entry or a name longer than any path is passed over, and what
// follows it is still looked at.
static
bool
tests_env_tools_long()
{
    const DPlace      place;
    const DPath       kept;
    const std::string has = place.directory("has");

    place.file(std::string("has/") + NAME, true);

    for (std::size_t length = 1900u; length < 2200u; ++length)
    {
        D_TEST_REQUIRE(!finds("/" + std::string(length, 'd')));
        D_TEST_REQUIRE(finds("/" + std::string(length, 'd') + SEPARATOR + has));
    }

    D_TEST_REQUIRE(d_setenv("PATH", has.c_str()) == 0);
    D_TEST_REQUIRE(d_env_archive_has_tool(
                       std::string(4000u, 'n').c_str()) == 0);

    return true;
}


//==============================================================================
// 2.  WHAT THE BUILD HAS
//==============================================================================

// tests_env_tools_backends
//   case: every backend has a name of its own, and no other number has one.
static
bool
tests_env_tools_backends()
{
    static const struct
    {
        int         backend;
        const char* name;
    } ROWS[] =
    {
        { D_ENV_ARCHIVE_BACKEND_NONE,       "none"       },
        { D_ENV_ARCHIVE_BACKEND_LIBARCHIVE, "libarchive" },
        { D_ENV_ARCHIVE_BACKEND_LIBZIP,     "libzip"     },
        { D_ENV_ARCHIVE_BACKEND_MINIZIP_NG, "minizip-ng" },
        { D_ENV_ARCHIVE_BACKEND_MINIZIP,    "minizip"    },
        { D_ENV_ARCHIVE_BACKEND_MINIZ,      "miniz"      },
        { D_ENV_ARCHIVE_BACKEND_LIBTAR,     "libtar"     },
        { D_ENV_ARCHIVE_BACKEND_LZMA_SDK,   "lzma-sdk"   },
        { D_ENV_ARCHIVE_BACKEND_BIT7Z,      "bit7z"      },
        { D_ENV_ARCHIVE_BACKEND_UNRAR,      "unrar"      },
        { D_ENV_ARCHIVE_BACKEND_RAR_TOOL,   "rar-tool"   },
        { D_ENV_ARCHIVE_BACKEND_BUILTIN,    "builtin"    }
    };
    std::set<int>         numbers;
    std::set<std::string> names;

    for (const auto& row : ROWS)
    {
        D_TEST_REQUIRE(d_env_archive_backend_name(row.backend) ==
                       std::string(row.name));
        D_TEST_REQUIRE(numbers.insert(row.backend).second);
        D_TEST_REQUIRE(names.insert(row.name).second);
    }

    for (int number = -5; number < 100; ++number)
    {
        D_TEST_REQUIRE((numbers.count(number) != 0u) ||
                       (d_env_archive_backend_name(number) ==
                        std::string("none")));
    }

    D_TEST_REQUIRE(d_env_archive_libarchive_runtime_version() != D_NULLPTR);
    D_TEST_REQUIRE((d_env_archive_libarchive_runtime_version() ==
                    std::string("unavailable")) ==
                   (D_ENV_ARCHIVE_HAVE_LIBARCHIVE == 0));

    return true;
}

// tests_env_tools_archive_info
//   case: the matrix printed is the one the macros give, and the tools are the
// ones on PATH.
static
bool
tests_env_tools_archive_info()
{
    const DPlace place;
    const DPath  kept;
    std::string  text;

    place.file("7z", true);
    place.file("rar", true);
    D_TEST_REQUIRE(d_setenv("PATH", place.root.string().c_str()) == 0);

    if (!printed(d_env_archive_print_info, text))
    {
        return true;
    }

    D_TEST_REQUIRE(says(text, "  tools on PATH: rar=1 unrar=0 7z=1 tar=0"));
    D_TEST_REQUIRE(says(text, able("zip   ",
                                   D_ENV_ARCHIVE_CAN_READ_ZIP,
                                   D_ENV_ARCHIVE_CAN_WRITE_ZIP)));
    D_TEST_REQUIRE(says(text, able("tar   ",
                                   D_ENV_ARCHIVE_CAN_READ_TAR,
                                   D_ENV_ARCHIVE_CAN_WRITE_TAR)));
    D_TEST_REQUIRE(says(text, able("gz    ",
                                   D_ENV_ARCHIVE_CAN_READ_GZ,
                                   D_ENV_ARCHIVE_CAN_WRITE_GZ)));
    D_TEST_REQUIRE(says(text, "  tar.gz: write=" +
                              std::to_string(D_ENV_ARCHIVE_CAN_WRITE_TGZ)));
    D_TEST_REQUIRE(says(text, able("7z    ",
                                   D_ENV_ARCHIVE_CAN_READ_7Z,
                                   D_ENV_ARCHIVE_CAN_WRITE_7Z)));
    D_TEST_REQUIRE(says(text, able("rar   ",
                                   D_ENV_ARCHIVE_CAN_READ_RAR,
                                   D_ENV_ARCHIVE_CAN_WRITE_RAR)));

    return true;
}

// tests_env_tools_curses
//   case: detection gives the same answer every time, and the features are that
// answer's.
static
bool
tests_env_tools_curses()
{
    const int         type = d_env_curses_detect();
    const std::string name = d_env_curses_get_name();
    const bool        none = (type == D_ENV_CURSES_TYPE_NONE);
    std::string       text;

    D_TEST_REQUIRE(d_env_curses_detect() == type);
    D_TEST_REQUIRE((name == "None") == none);
    D_TEST_REQUIRE(d_env_curses_get_version() != D_NULLPTR);
    D_TEST_REQUIRE(d_env_curses_has_feature(0) == 0);

    static const int FEATURES[] =
    {
        D_ENV_CURSES_FEAT_COLOR,  D_ENV_CURSES_FEAT_WIDE,
        D_ENV_CURSES_FEAT_MOUSE,  D_ENV_CURSES_FEAT_RESIZE,
        D_ENV_CURSES_FEAT_EXTENDED
    };

#if D_ENV_CURSES_AVAILABLE
    D_TEST_REQUIRE(type == static_cast<int>(D_ENV_CURSES_TYPE));
    D_TEST_REQUIRE(name == D_ENV_CURSES_NAME);

    for (const int feature : FEATURES)
    {
        D_TEST_REQUIRE((d_env_curses_has_feature(feature) != 0) ==
                       ((D_ENV_CURSES_FEATURES & feature) != 0));
    }
#else
    for (const int feature : FEATURES)
    {
        D_TEST_REQUIRE((!none) || (d_env_curses_has_feature(feature) == 0));
    }
#endif

    D_TEST_REQUIRE(d_env_curses_supports_color() ==
                   d_env_curses_has_feature(D_ENV_CURSES_FEAT_COLOR));
    D_TEST_REQUIRE(d_env_curses_supports_wide() ==
                   d_env_curses_has_feature(D_ENV_CURSES_FEAT_WIDE));
    D_TEST_REQUIRE(d_env_curses_supports_mouse() ==
                   d_env_curses_has_feature(D_ENV_CURSES_FEAT_MOUSE));

    if (!printed(d_env_curses_print_info, text))
    {
        return true;
    }

    D_TEST_REQUIRE(says(text, "Status:          Not available") == none);
    D_TEST_REQUIRE(says(text, "Status:          Available") == !none);
    D_TEST_REQUIRE(says(text, "Library:         " + name) == !none);

    return true;
}

NS_END  // testing
NS_END  // djinterp

int
main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec PROGRAMS[] =
    {
        D_TEST_CASE(tests_env_tools_named, "a program by its path"),
        D_TEST_CASE(tests_env_tools_path, "a program on PATH"),
        D_TEST_CASE(tests_env_tools_long, "entries longer than a path")
    };
    static const struct dj_test_case_spec BUILD[] =
    {
        D_TEST_CASE(tests_env_tools_backends, "the backends' names"),
        D_TEST_CASE(tests_env_tools_archive_info, "what archives it can do"),
        D_TEST_CASE(tests_env_tools_curses, "curses, or none")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "programs",
          "looking for a program",
          PROGRAMS,
          sizeof(PROGRAMS) / sizeof(PROGRAMS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR },
        { "build",
          "what the build has",
          BUILD,
          sizeof(BUILD) / sizeof(BUILD[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "env tools",
        "what env finds out while the program runs",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "env tools",
                              modules,
                              1);
}
