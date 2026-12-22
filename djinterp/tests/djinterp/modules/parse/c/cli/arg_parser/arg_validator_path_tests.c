/*******************************************************************************
* djinterp [parse.cli]                                arg_validator_path_tests.c
*
* The suite of the validators that ask the file system, declared in
* arg_validator_path_tests.h.
*   Each section makes, in a scratch directory it then works in, the tree
* CLI11's validators were run over (probes/xval/setup.sh): files empty and
* not, a directory and a file in it, an executable, a read-only file, a
* file whose name is UTF-8, and, on POSIX, symbolic links - to a file, to
* the directory, to nothing - a FIFO and a file of mode 000. The names are
* relative, so every transcript is the same text in every run.
*   The transcripts are CLI11 2.7.2's: on POSIX, built with libstdc++ on
* Linux; on Windows, built with llvm-mingw's libc++ and run under Wine. The
* names whose answers are the same on both systems share one transcript;
* the execute permission, which Windows grants to every file, and the names
* only one system has, have one for each. A UTF-8 name departs from CLI11
* on Windows, as its constant says: here every validator reads it as the
* file's name, on every system (ISSUES 26).
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/parse/c/cli/arg_parser/arg_validator_path_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.13
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "./arg_validator_path_tests.h"  // corresponding header
// std
#include <stdbool.h>  // bool, true, false
#include <stddef.h>   // size_t, NULL
// djinterp
#include "../../../../../../../inc/djinterp/c/util/sink_common.h"  // dj_pack_text
#include "../../../../../../../inc/djinterp/modules/parse/config/c/cli/arg_parser/cfg_arg_parser.h"  // the knob
#include "../../../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_common.h"  // statuses, buffers
#include "../../../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_type.h"  // D_ARG_BUILTIN_STRING
#include "../../../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_validator.h"  // running, copies
#include "../../../../../../../inc/djinterp/modules/parse/c/cli/arg_parser/arg_validator_path.h"  // the path validators
#include "../../tests_section.h"  // dj_tests_section
#include "./arg_tests_files.h"  // the scratch directory
#include "./arg_tests_support.h"  // transcripts, parses, kinds

#if (D_INTERNAL_ARG_PARSER_PATH_VALIDATORS == 1)


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================

// dj_internal_portable
//   constant: the names the validators are run over on every system, as
// CLI11's were: each kind of thing in the tree, a name nothing has, the
// empty name, a name found only under the default path, a directory with a
// final separator, and a doubled separator.
static const char* const dj_internal_portable[] =
{
    "tree/file0", "tree/file10", "tree/dir", "tree/exec", "tree/ro",
    "tree/missing", "", "inner.txt", "tree/dir/inner.txt", "tree/dir/",
    "tree//file10", "missing.txt"
};

// PORTABLE_COUNT
//   constant: how many names dj_internal_portable holds.
static const size_t PORTABLE_COUNT = D_ARRAY_COUNT(dj_internal_portable);

// dj_internal_posix_names
//   constant: the names only POSIX has - the links, the FIFO, the file of
// mode 000, the null device - as CLI11's validators were run over them,
// then names with a backslash, which POSIX reads as part of the name.
static const char* const dj_internal_posix_names[] =
{
    "tree/link_file", "tree/link_dir", "tree/broken", "tree/fifo",
    "tree/noperm", "/dev/null", "tree\\file10", "tree\\dir",
    "tree\\dir\\inner.txt", "tree\\dir\\", "tree\\missing"
};

// dj_internal_windows_names
//   constant: the names whose answer is Windows' own: the same names with a
// backslash, which separates there, and names in another case, which
// Windows matches without regard to it.
static const char* const dj_internal_windows_names[] =
{
    "tree\\file10", "tree\\dir", "tree\\dir\\inner.txt", "tree\\dir\\",
    "tree\\missing", "TREE/FILE10", "tree/DIR", "Tree/Dir/Inner.TXT"
};

// dj_internal_utf8_names
//   constant: the name of the tree's file whose name is UTF-8, "été.txt".
static const char* const dj_internal_utf8_names[] =
{
    "tree/\xc3\xa9t\xc3\xa9.txt"
};

// dj_internal_e_file
//   constant: CLI11's ExistingFile over dj_internal_portable.
static const char dj_internal_e_file[] =
    "desc <FILE>\n"
    "[tree/file0] -> pass <tree/file0>\n"
    "[tree/file10] -> pass <tree/file10>\n"
    "[tree/dir] -> fail <File is actually a directory: tree/dir>\n"
    "[tree/exec] -> pass <tree/exec>\n"
    "[tree/ro] -> pass <tree/ro>\n"
    "[tree/missing] -> fail <File does not exist: tree/missing>\n"
    "[] -> fail <File name is missing.>\n"
    "[inner.txt] -> fail <File does not exist: inner.txt>\n"
    "[tree/dir/inner.txt] -> pass <tree/dir/inner.txt>\n"
    "[tree/dir/] -> fail <File is actually a directory: tree/dir/>\n"
    "[tree//file10] -> pass <tree//file10>\n"
    "[missing.txt] -> fail <File does not exist: missing.txt>\n";

// dj_internal_e_dir
//   constant: CLI11's ExistingDirectory over dj_internal_portable.
static const char dj_internal_e_dir[] =
    "desc <DIR>\n"
    "[tree/file0] -> fail <Directory is actually a file: tree/file0>\n"
    "[tree/file10] -> fail <Directory is actually a file: tree/file10>\n"
    "[tree/dir] -> pass <tree/dir>\n"
    "[tree/exec] -> fail <Directory is actually a file: tree/exec>\n"
    "[tree/ro] -> fail <Directory is actually a file: tree/ro>\n"
    "[tree/missing] -> fail <Directory does not exist: tree/missing>\n"
    "[] -> fail <Directory does not exist: >\n"
    "[inner.txt] -> fail <Directory does not exist: inner.txt>\n"
    "[tree/dir/inner.txt] -> fail <Directory is actually a file: "
    "tree/dir/inner.txt>\n"
    "[tree/dir/] -> pass <tree/dir/>\n"
    "[tree//file10] -> fail <Directory is actually a file: tree//file10>\n"
    "[missing.txt] -> fail <Directory does not exist: missing.txt>\n";

// dj_internal_e_path
//   constant: CLI11's ExistingPath over dj_internal_portable.
static const char dj_internal_e_path[] =
    "desc <PATH(existing)>\n"
    "[tree/file0] -> pass <tree/file0>\n"
    "[tree/file10] -> pass <tree/file10>\n"
    "[tree/dir] -> pass <tree/dir>\n"
    "[tree/exec] -> pass <tree/exec>\n"
    "[tree/ro] -> pass <tree/ro>\n"
    "[tree/missing] -> fail <Path does not exist: tree/missing>\n"
    "[] -> fail <Path does not exist: >\n"
    "[inner.txt] -> fail <Path does not exist: inner.txt>\n"
    "[tree/dir/inner.txt] -> pass <tree/dir/inner.txt>\n"
    "[tree/dir/] -> pass <tree/dir/>\n"
    "[tree//file10] -> pass <tree//file10>\n"
    "[missing.txt] -> fail <Path does not exist: missing.txt>\n";

// dj_internal_e_none
//   constant: CLI11's NonexistentPath over dj_internal_portable.
static const char dj_internal_e_none[] =
    "desc <PATH(non-existing)>\n"
    "[tree/file0] -> fail <Path already exists: tree/file0>\n"
    "[tree/file10] -> fail <Path already exists: tree/file10>\n"
    "[tree/dir] -> fail <Path already exists: tree/dir>\n"
    "[tree/exec] -> fail <Path already exists: tree/exec>\n"
    "[tree/ro] -> fail <Path already exists: tree/ro>\n"
    "[tree/missing] -> pass <tree/missing>\n"
    "[] -> pass <>\n"
    "[inner.txt] -> pass <inner.txt>\n"
    "[tree/dir/inner.txt] -> fail <Path already exists: tree/dir/inner.txt>\n"
    "[tree/dir/] -> fail <Path already exists: tree/dir/>\n"
    "[tree//file10] -> fail <Path already exists: tree//file10>\n"
    "[missing.txt] -> pass <missing.txt>\n";

// dj_internal_s_def
//   constant: CLI11's FileOnDefaultPath("tree/dir") over dj_internal_portable.
static const char dj_internal_s_def[] =
    "desc <FILE>\n"
    "[tree/file0] -> pass <tree/file0>\n"
    "[tree/file10] -> pass <tree/file10>\n"
    "[tree/dir] -> pass <tree/dir>\n"
    "[tree/exec] -> pass <tree/exec>\n"
    "[tree/ro] -> pass <tree/ro>\n"
    "[tree/missing] -> fail <File does not exist: tree/missing>\n"
    "[] -> fail <File does not exist: >\n"
    "[inner.txt] -> pass <tree/dir/inner.txt>\n"
    "[tree/dir/inner.txt] -> pass <tree/dir/inner.txt>\n"
    "[tree/dir/] -> pass <tree/dir/>\n"
    "[tree//file10] -> pass <tree//file10>\n"
    "[missing.txt] -> fail <File does not exist: missing.txt>\n";

// dj_internal_s_def2
//   constant: CLI11's FileOnDefaultPath("tree/dir/", false) over
// dj_internal_portable.
static const char dj_internal_s_def2[] =
    "desc <FILE>\n"
    "[tree/file0] -> pass <tree/file0>\n"
    "[tree/file10] -> pass <tree/file10>\n"
    "[tree/dir] -> pass <tree/dir>\n"
    "[tree/exec] -> pass <tree/exec>\n"
    "[tree/ro] -> pass <tree/ro>\n"
    "[tree/missing] -> pass <tree/missing>\n"
    "[] -> pass <>\n"
    "[inner.txt] -> pass <tree/dir/inner.txt>\n"
    "[tree/dir/inner.txt] -> pass <tree/dir/inner.txt>\n"
    "[tree/dir/] -> pass <tree/dir/>\n"
    "[tree//file10] -> pass <tree//file10>\n"
    "[missing.txt] -> pass <missing.txt>\n";

// dj_internal_s_def3
//   constant: CLI11's FileOnDefaultPath("") over dj_internal_portable.
static const char dj_internal_s_def3[] =
    "desc <FILE>\n"
    "[tree/file0] -> pass <tree/file0>\n"
    "[tree/file10] -> pass <tree/file10>\n"
    "[tree/dir] -> pass <tree/dir>\n"
    "[tree/exec] -> pass <tree/exec>\n"
    "[tree/ro] -> pass <tree/ro>\n"
    "[tree/missing] -> fail <File does not exist: tree/missing>\n"
    "[] -> fail <File does not exist: >\n"
    "[inner.txt] -> fail <File does not exist: inner.txt>\n"
    "[tree/dir/inner.txt] -> pass <tree/dir/inner.txt>\n"
    "[tree/dir/] -> pass <tree/dir/>\n"
    "[tree//file10] -> pass <tree//file10>\n"
    "[missing.txt] -> fail <File does not exist: missing.txt>\n";

// dj_internal_s_def4
//   constant: CLI11's FileOnDefaultPath("tree\\") over dj_internal_portable.
static const char dj_internal_s_def4[] =
    "desc <FILE>\n"
    "[tree/file0] -> pass <tree/file0>\n"
    "[tree/file10] -> pass <tree/file10>\n"
    "[tree/dir] -> pass <tree/dir>\n"
    "[tree/exec] -> pass <tree/exec>\n"
    "[tree/ro] -> pass <tree/ro>\n"
    "[tree/missing] -> fail <File does not exist: tree/missing>\n"
    "[] -> fail <File does not exist: >\n"
    "[inner.txt] -> fail <File does not exist: inner.txt>\n"
    "[tree/dir/inner.txt] -> pass <tree/dir/inner.txt>\n"
    "[tree/dir/] -> pass <tree/dir/>\n"
    "[tree//file10] -> pass <tree//file10>\n"
    "[missing.txt] -> fail <File does not exist: missing.txt>\n";

// dj_internal_r_read
//   constant: CLI11's ReadPermissions over dj_internal_portable.
static const char dj_internal_r_read[] =
    "desc <Path with read permission>\n"
    "[tree/file0] -> pass <tree/file0>\n"
    "[tree/file10] -> pass <tree/file10>\n"
    "[tree/dir] -> pass <tree/dir>\n"
    "[tree/exec] -> pass <tree/exec>\n"
    "[tree/ro] -> pass <tree/ro>\n"
    "[tree/missing] -> fail <Path does not exist: tree/missing>\n"
    "[] -> fail <Path does not exist: >\n"
    "[inner.txt] -> fail <Path does not exist: inner.txt>\n"
    "[tree/dir/inner.txt] -> pass <tree/dir/inner.txt>\n"
    "[tree/dir/] -> pass <tree/dir/>\n"
    "[tree//file10] -> pass <tree//file10>\n"
    "[missing.txt] -> fail <Path does not exist: missing.txt>\n";

// dj_internal_r_write
//   constant: CLI11's WritePermissions over dj_internal_portable.
static const char dj_internal_r_write[] =
    "desc <Path with write permission>\n"
    "[tree/file0] -> pass <tree/file0>\n"
    "[tree/file10] -> pass <tree/file10>\n"
    "[tree/dir] -> pass <tree/dir>\n"
    "[tree/exec] -> pass <tree/exec>\n"
    "[tree/ro] -> fail <Path does not have required permissions: tree/ro>\n"
    "[tree/missing] -> fail <Path does not exist: tree/missing>\n"
    "[] -> fail <Path does not exist: >\n"
    "[inner.txt] -> fail <Path does not exist: inner.txt>\n"
    "[tree/dir/inner.txt] -> pass <tree/dir/inner.txt>\n"
    "[tree/dir/] -> pass <tree/dir/>\n"
    "[tree//file10] -> pass <tree//file10>\n"
    "[missing.txt] -> fail <Path does not exist: missing.txt>\n";

// dj_internal_r_exec
//   constant: CLI11's ExecPermissions over dj_internal_portable, on POSIX.
static const char dj_internal_r_exec[] =
    "desc <Path with exec permission>\n"
    "[tree/file0] -> fail <Path does not have required permissions: "
    "tree/file0>\n"
    "[tree/file10] -> fail <Path does not have required permissions: "
    "tree/file10>\n"
    "[tree/dir] -> pass <tree/dir>\n"
    "[tree/exec] -> pass <tree/exec>\n"
    "[tree/ro] -> fail <Path does not have required permissions: tree/ro>\n"
    "[tree/missing] -> fail <Path does not exist: tree/missing>\n"
    "[] -> fail <Path does not exist: >\n"
    "[inner.txt] -> fail <Path does not exist: inner.txt>\n"
    "[tree/dir/inner.txt] -> fail <Path does not have required permissions: "
    "tree/dir/inner.txt>\n"
    "[tree/dir/] -> pass <tree/dir/>\n"
    "[tree//file10] -> fail <Path does not have required permissions: "
    "tree//file10>\n"
    "[missing.txt] -> fail <Path does not exist: missing.txt>\n";

// dj_internal_r_exec_windows
//   constant: CLI11's ExecPermissions over dj_internal_portable, on Windows,
// which grants execution to everything that exists.
static const char dj_internal_r_exec_windows[] =
    "desc <Path with exec permission>\n"
    "[tree/file0] -> pass <tree/file0>\n"
    "[tree/file10] -> pass <tree/file10>\n"
    "[tree/dir] -> pass <tree/dir>\n"
    "[tree/exec] -> pass <tree/exec>\n"
    "[tree/ro] -> pass <tree/ro>\n"
    "[tree/missing] -> fail <Path does not exist: tree/missing>\n"
    "[] -> fail <Path does not exist: >\n"
    "[inner.txt] -> fail <Path does not exist: inner.txt>\n"
    "[tree/dir/inner.txt] -> pass <tree/dir/inner.txt>\n"
    "[tree/dir/] -> pass <tree/dir/>\n"
    "[tree//file10] -> pass <tree//file10>\n"
    "[missing.txt] -> fail <Path does not exist: missing.txt>\n";

// dj_internal_z_size
//   constant: CLI11's FileSizeValidator(5) over dj_internal_portable.
static const char dj_internal_z_size[] =
    "desc <File size at least 5 bytes>\n"
    "[tree/file0] -> fail <File size 0 bytes is less than minimum 5 bytes>\n"
    "[tree/file10] -> pass <tree/file10>\n"
    "[tree/dir] -> fail <Error getting file size: Is a directory>\n"
    "[tree/exec] -> pass <tree/exec>\n"
    "[tree/ro] -> fail <File size 2 bytes is less than minimum 5 bytes>\n"
    "[tree/missing] -> fail <File does not exist: tree/missing>\n"
    "[] -> fail <File does not exist: >\n"
    "[inner.txt] -> fail <File does not exist: inner.txt>\n"
    "[tree/dir/inner.txt] -> fail <File size 1 bytes is less than minimum 5 "
    "bytes>\n"
    "[tree/dir/] -> fail <Error getting file size: Is a directory>\n"
    "[tree//file10] -> pass <tree//file10>\n"
    "[missing.txt] -> fail <File does not exist: missing.txt>\n";

// dj_internal_z_size2
//   constant: CLI11's FileSizeValidator(1, 9) over dj_internal_portable.
static const char dj_internal_z_size2[] =
    "desc <File size between 1 and 9 bytes>\n"
    "[tree/file0] -> fail <File size 0 bytes is less than minimum 1 bytes>\n"
    "[tree/file10] -> fail <File size 10 bytes exceeds maximum 9 bytes>\n"
    "[tree/dir] -> fail <Error getting file size: Is a directory>\n"
    "[tree/exec] -> fail <File size 10 bytes exceeds maximum 9 bytes>\n"
    "[tree/ro] -> pass <tree/ro>\n"
    "[tree/missing] -> fail <File does not exist: tree/missing>\n"
    "[] -> fail <File does not exist: >\n"
    "[inner.txt] -> fail <File does not exist: inner.txt>\n"
    "[tree/dir/inner.txt] -> pass <tree/dir/inner.txt>\n"
    "[tree/dir/] -> fail <Error getting file size: Is a directory>\n"
    "[tree//file10] -> fail <File size 10 bytes exceeds maximum 9 bytes>\n"
    "[missing.txt] -> fail <File does not exist: missing.txt>\n";

// dj_internal_z_nonempty
//   constant: CLI11's NonEmptyFile over dj_internal_portable.
static const char dj_internal_z_nonempty[] =
    "desc <File size at least 1 bytes>\n"
    "[tree/file0] -> fail <File size 0 bytes is less than minimum 1 bytes>\n"
    "[tree/file10] -> pass <tree/file10>\n"
    "[tree/dir] -> fail <Error getting file size: Is a directory>\n"
    "[tree/exec] -> pass <tree/exec>\n"
    "[tree/ro] -> pass <tree/ro>\n"
    "[tree/missing] -> fail <File does not exist: tree/missing>\n"
    "[] -> fail <File does not exist: >\n"
    "[inner.txt] -> fail <File does not exist: inner.txt>\n"
    "[tree/dir/inner.txt] -> pass <tree/dir/inner.txt>\n"
    "[tree/dir/] -> fail <Error getting file size: Is a directory>\n"
    "[tree//file10] -> pass <tree//file10>\n"
    "[missing.txt] -> fail <File does not exist: missing.txt>\n";

// dj_internal_posix_file
//   constant: CLI11's ExistingFile over dj_internal_posix_names, on POSIX.
static const char dj_internal_posix_file[] =
    "desc <FILE>\n"
    "[tree/link_file] -> pass <tree/link_file>\n"
    "[tree/link_dir] -> fail <File is actually a directory: tree/link_dir>\n"
    "[tree/broken] -> fail <File does not exist: tree/broken>\n"
    "[tree/fifo] -> pass <tree/fifo>\n"
    "[tree/noperm] -> pass <tree/noperm>\n"
    "[/dev/null] -> pass </dev/null>\n"
    "[tree\\file10] -> fail <File does not exist: tree\\file10>\n"
    "[tree\\dir] -> fail <File does not exist: tree\\dir>\n"
    "[tree\\dir\\inner.txt] -> fail <File does not exist: "
    "tree\\dir\\inner.txt>\n"
    "[tree\\dir\\] -> fail <File does not exist: tree\\dir\\>\n"
    "[tree\\missing] -> fail <File does not exist: tree\\missing>\n";

// dj_internal_posix_dir
//   constant: CLI11's ExistingDirectory over dj_internal_posix_names, on POSIX.
static const char dj_internal_posix_dir[] =
    "desc <DIR>\n"
    "[tree/link_file] -> fail <Directory is actually a file: tree/link_file>\n"
    "[tree/link_dir] -> pass <tree/link_dir>\n"
    "[tree/broken] -> fail <Directory does not exist: tree/broken>\n"
    "[tree/fifo] -> fail <Directory is actually a file: tree/fifo>\n"
    "[tree/noperm] -> fail <Directory is actually a file: tree/noperm>\n"
    "[/dev/null] -> fail <Directory is actually a file: /dev/null>\n"
    "[tree\\file10] -> fail <Directory does not exist: tree\\file10>\n"
    "[tree\\dir] -> fail <Directory does not exist: tree\\dir>\n"
    "[tree\\dir\\inner.txt] -> fail <Directory does not exist: "
    "tree\\dir\\inner.txt>\n"
    "[tree\\dir\\] -> fail <Directory does not exist: tree\\dir\\>\n"
    "[tree\\missing] -> fail <Directory does not exist: tree\\missing>\n";

// dj_internal_posix_path
//   constant: CLI11's ExistingPath over dj_internal_posix_names, on POSIX.
static const char dj_internal_posix_path[] =
    "desc <PATH(existing)>\n"
    "[tree/link_file] -> pass <tree/link_file>\n"
    "[tree/link_dir] -> pass <tree/link_dir>\n"
    "[tree/broken] -> fail <Path does not exist: tree/broken>\n"
    "[tree/fifo] -> pass <tree/fifo>\n"
    "[tree/noperm] -> pass <tree/noperm>\n"
    "[/dev/null] -> pass </dev/null>\n"
    "[tree\\file10] -> fail <Path does not exist: tree\\file10>\n"
    "[tree\\dir] -> fail <Path does not exist: tree\\dir>\n"
    "[tree\\dir\\inner.txt] -> fail <Path does not exist: "
    "tree\\dir\\inner.txt>\n"
    "[tree\\dir\\] -> fail <Path does not exist: tree\\dir\\>\n"
    "[tree\\missing] -> fail <Path does not exist: tree\\missing>\n";

// dj_internal_posix_none
//   constant: CLI11's NonexistentPath over dj_internal_posix_names, on POSIX.
static const char dj_internal_posix_none[] =
    "desc <PATH(non-existing)>\n"
    "[tree/link_file] -> fail <Path already exists: tree/link_file>\n"
    "[tree/link_dir] -> fail <Path already exists: tree/link_dir>\n"
    "[tree/broken] -> pass <tree/broken>\n"
    "[tree/fifo] -> fail <Path already exists: tree/fifo>\n"
    "[tree/noperm] -> fail <Path already exists: tree/noperm>\n"
    "[/dev/null] -> fail <Path already exists: /dev/null>\n"
    "[tree\\file10] -> pass <tree\\file10>\n"
    "[tree\\dir] -> pass <tree\\dir>\n"
    "[tree\\dir\\inner.txt] -> pass <tree\\dir\\inner.txt>\n"
    "[tree\\dir\\] -> pass <tree\\dir\\>\n"
    "[tree\\missing] -> pass <tree\\missing>\n";

// dj_internal_posix_def
//   constant: CLI11's FileOnDefaultPath("tree/dir") over
// dj_internal_posix_names, on POSIX.
static const char dj_internal_posix_def[] =
    "desc <FILE>\n"
    "[tree/link_file] -> pass <tree/link_file>\n"
    "[tree/link_dir] -> pass <tree/link_dir>\n"
    "[tree/broken] -> fail <File does not exist: tree/broken>\n"
    "[tree/fifo] -> pass <tree/fifo>\n"
    "[tree/noperm] -> pass <tree/noperm>\n"
    "[/dev/null] -> pass </dev/null>\n"
    "[tree\\file10] -> fail <File does not exist: tree\\file10>\n"
    "[tree\\dir] -> fail <File does not exist: tree\\dir>\n"
    "[tree\\dir\\inner.txt] -> fail <File does not exist: "
    "tree\\dir\\inner.txt>\n"
    "[tree\\dir\\] -> fail <File does not exist: tree\\dir\\>\n"
    "[tree\\missing] -> fail <File does not exist: tree\\missing>\n";

// dj_internal_posix_read
//   constant: CLI11's ReadPermissions over dj_internal_posix_names, on POSIX.
static const char dj_internal_posix_read[] =
    "desc <Path with read permission>\n"
    "[tree/link_file] -> pass <tree/link_file>\n"
    "[tree/link_dir] -> pass <tree/link_dir>\n"
    "[tree/broken] -> fail <Path does not exist: tree/broken>\n"
    "[tree/fifo] -> pass <tree/fifo>\n"
    "[tree/noperm] -> fail <Path does not have required permissions: "
    "tree/noperm>\n"
    "[/dev/null] -> pass </dev/null>\n"
    "[tree\\file10] -> fail <Path does not exist: tree\\file10>\n"
    "[tree\\dir] -> fail <Path does not exist: tree\\dir>\n"
    "[tree\\dir\\inner.txt] -> fail <Path does not exist: "
    "tree\\dir\\inner.txt>\n"
    "[tree\\dir\\] -> fail <Path does not exist: tree\\dir\\>\n"
    "[tree\\missing] -> fail <Path does not exist: tree\\missing>\n";

// dj_internal_posix_write
//   constant: CLI11's WritePermissions over dj_internal_posix_names, on POSIX.
static const char dj_internal_posix_write[] =
    "desc <Path with write permission>\n"
    "[tree/link_file] -> pass <tree/link_file>\n"
    "[tree/link_dir] -> pass <tree/link_dir>\n"
    "[tree/broken] -> fail <Path does not exist: tree/broken>\n"
    "[tree/fifo] -> pass <tree/fifo>\n"
    "[tree/noperm] -> fail <Path does not have required permissions: "
    "tree/noperm>\n"
    "[/dev/null] -> pass </dev/null>\n"
    "[tree\\file10] -> fail <Path does not exist: tree\\file10>\n"
    "[tree\\dir] -> fail <Path does not exist: tree\\dir>\n"
    "[tree\\dir\\inner.txt] -> fail <Path does not exist: "
    "tree\\dir\\inner.txt>\n"
    "[tree\\dir\\] -> fail <Path does not exist: tree\\dir\\>\n"
    "[tree\\missing] -> fail <Path does not exist: tree\\missing>\n";

// dj_internal_posix_exec
//   constant: CLI11's ExecPermissions over dj_internal_posix_names, on POSIX.
static const char dj_internal_posix_exec[] =
    "desc <Path with exec permission>\n"
    "[tree/link_file] -> fail <Path does not have required permissions: "
    "tree/link_file>\n"
    "[tree/link_dir] -> pass <tree/link_dir>\n"
    "[tree/broken] -> fail <Path does not exist: tree/broken>\n"
    "[tree/fifo] -> fail <Path does not have required permissions: tree/fifo>\n"
    "[tree/noperm] -> fail <Path does not have required permissions: "
    "tree/noperm>\n"
    "[/dev/null] -> fail <Path does not have required permissions: /dev/null>\n"
    "[tree\\file10] -> fail <Path does not exist: tree\\file10>\n"
    "[tree\\dir] -> fail <Path does not exist: tree\\dir>\n"
    "[tree\\dir\\inner.txt] -> fail <Path does not exist: "
    "tree\\dir\\inner.txt>\n"
    "[tree\\dir\\] -> fail <Path does not exist: tree\\dir\\>\n"
    "[tree\\missing] -> fail <Path does not exist: tree\\missing>\n";

// dj_internal_posix_size
//   constant: CLI11's FileSizeValidator(5) over dj_internal_posix_names, on
// POSIX.
static const char dj_internal_posix_size[] =
    "desc <File size at least 5 bytes>\n"
    "[tree/link_file] -> pass <tree/link_file>\n"
    "[tree/link_dir] -> fail <Error getting file size: Is a directory>\n"
    "[tree/broken] -> fail <File does not exist: tree/broken>\n"
    "[tree/fifo] -> fail <Error getting file size: Operation not supported>\n"
    "[tree/noperm] -> pass <tree/noperm>\n"
    "[/dev/null] -> fail <Error getting file size: Operation not supported>\n"
    "[tree\\file10] -> fail <File does not exist: tree\\file10>\n"
    "[tree\\dir] -> fail <File does not exist: tree\\dir>\n"
    "[tree\\dir\\inner.txt] -> fail <File does not exist: "
    "tree\\dir\\inner.txt>\n"
    "[tree\\dir\\] -> fail <File does not exist: tree\\dir\\>\n"
    "[tree\\missing] -> fail <File does not exist: tree\\missing>\n";

// dj_internal_windows_file
//   constant: CLI11's ExistingFile over dj_internal_windows_names, on Windows.
static const char dj_internal_windows_file[] =
    "desc <FILE>\n"
    "[tree\\file10] -> pass <tree\\file10>\n"
    "[tree\\dir] -> fail <File is actually a directory: tree\\dir>\n"
    "[tree\\dir\\inner.txt] -> pass <tree\\dir\\inner.txt>\n"
    "[tree\\dir\\] -> fail <File is actually a directory: tree\\dir\\>\n"
    "[tree\\missing] -> fail <File does not exist: tree\\missing>\n"
    "[TREE/FILE10] -> pass <TREE/FILE10>\n"
    "[tree/DIR] -> fail <File is actually a directory: tree/DIR>\n"
    "[Tree/Dir/Inner.TXT] -> pass <Tree/Dir/Inner.TXT>\n";

// dj_internal_windows_dir
//   constant: CLI11's ExistingDirectory over dj_internal_windows_names, on
// Windows.
static const char dj_internal_windows_dir[] =
    "desc <DIR>\n"
    "[tree\\file10] -> fail <Directory is actually a file: tree\\file10>\n"
    "[tree\\dir] -> pass <tree\\dir>\n"
    "[tree\\dir\\inner.txt] -> fail <Directory is actually a file: "
    "tree\\dir\\inner.txt>\n"
    "[tree\\dir\\] -> pass <tree\\dir\\>\n"
    "[tree\\missing] -> fail <Directory does not exist: tree\\missing>\n"
    "[TREE/FILE10] -> fail <Directory is actually a file: TREE/FILE10>\n"
    "[tree/DIR] -> pass <tree/DIR>\n"
    "[Tree/Dir/Inner.TXT] -> fail <Directory is actually a file: "
    "Tree/Dir/Inner.TXT>\n";

// dj_internal_windows_path
//   constant: CLI11's ExistingPath over dj_internal_windows_names, on Windows.
static const char dj_internal_windows_path[] =
    "desc <PATH(existing)>\n"
    "[tree\\file10] -> pass <tree\\file10>\n"
    "[tree\\dir] -> pass <tree\\dir>\n"
    "[tree\\dir\\inner.txt] -> pass <tree\\dir\\inner.txt>\n"
    "[tree\\dir\\] -> pass <tree\\dir\\>\n"
    "[tree\\missing] -> fail <Path does not exist: tree\\missing>\n"
    "[TREE/FILE10] -> pass <TREE/FILE10>\n"
    "[tree/DIR] -> pass <tree/DIR>\n"
    "[Tree/Dir/Inner.TXT] -> pass <Tree/Dir/Inner.TXT>\n";

// dj_internal_windows_none
//   constant: CLI11's NonexistentPath over dj_internal_windows_names, on
// Windows.
static const char dj_internal_windows_none[] =
    "desc <PATH(non-existing)>\n"
    "[tree\\file10] -> fail <Path already exists: tree\\file10>\n"
    "[tree\\dir] -> fail <Path already exists: tree\\dir>\n"
    "[tree\\dir\\inner.txt] -> fail <Path already exists: "
    "tree\\dir\\inner.txt>\n"
    "[tree\\dir\\] -> fail <Path already exists: tree\\dir\\>\n"
    "[tree\\missing] -> pass <tree\\missing>\n"
    "[TREE/FILE10] -> fail <Path already exists: TREE/FILE10>\n"
    "[tree/DIR] -> fail <Path already exists: tree/DIR>\n"
    "[Tree/Dir/Inner.TXT] -> fail <Path already exists: Tree/Dir/Inner.TXT>\n";

// dj_internal_windows_def
//   constant: CLI11's FileOnDefaultPath("tree/dir") over
// dj_internal_windows_names, on Windows.
static const char dj_internal_windows_def[] =
    "desc <FILE>\n"
    "[tree\\file10] -> pass <tree\\file10>\n"
    "[tree\\dir] -> pass <tree\\dir>\n"
    "[tree\\dir\\inner.txt] -> pass <tree\\dir\\inner.txt>\n"
    "[tree\\dir\\] -> pass <tree\\dir\\>\n"
    "[tree\\missing] -> fail <File does not exist: tree\\missing>\n"
    "[TREE/FILE10] -> pass <TREE/FILE10>\n"
    "[tree/DIR] -> pass <tree/DIR>\n"
    "[Tree/Dir/Inner.TXT] -> pass <Tree/Dir/Inner.TXT>\n";

// dj_internal_windows_read
//   constant: CLI11's ReadPermissions over dj_internal_windows_names, on
// Windows.
static const char dj_internal_windows_read[] =
    "desc <Path with read permission>\n"
    "[tree\\file10] -> pass <tree\\file10>\n"
    "[tree\\dir] -> pass <tree\\dir>\n"
    "[tree\\dir\\inner.txt] -> pass <tree\\dir\\inner.txt>\n"
    "[tree\\dir\\] -> pass <tree\\dir\\>\n"
    "[tree\\missing] -> fail <Path does not exist: tree\\missing>\n"
    "[TREE/FILE10] -> pass <TREE/FILE10>\n"
    "[tree/DIR] -> pass <tree/DIR>\n"
    "[Tree/Dir/Inner.TXT] -> pass <Tree/Dir/Inner.TXT>\n";

// dj_internal_windows_write
//   constant: CLI11's WritePermissions over dj_internal_windows_names, on
// Windows.
static const char dj_internal_windows_write[] =
    "desc <Path with write permission>\n"
    "[tree\\file10] -> pass <tree\\file10>\n"
    "[tree\\dir] -> pass <tree\\dir>\n"
    "[tree\\dir\\inner.txt] -> pass <tree\\dir\\inner.txt>\n"
    "[tree\\dir\\] -> pass <tree\\dir\\>\n"
    "[tree\\missing] -> fail <Path does not exist: tree\\missing>\n"
    "[TREE/FILE10] -> pass <TREE/FILE10>\n"
    "[tree/DIR] -> pass <tree/DIR>\n"
    "[Tree/Dir/Inner.TXT] -> pass <Tree/Dir/Inner.TXT>\n";

// dj_internal_windows_exec
//   constant: CLI11's ExecPermissions over dj_internal_windows_names, on
// Windows.
static const char dj_internal_windows_exec[] =
    "desc <Path with exec permission>\n"
    "[tree\\file10] -> pass <tree\\file10>\n"
    "[tree\\dir] -> pass <tree\\dir>\n"
    "[tree\\dir\\inner.txt] -> pass <tree\\dir\\inner.txt>\n"
    "[tree\\dir\\] -> pass <tree\\dir\\>\n"
    "[tree\\missing] -> fail <Path does not exist: tree\\missing>\n"
    "[TREE/FILE10] -> pass <TREE/FILE10>\n"
    "[tree/DIR] -> pass <tree/DIR>\n"
    "[Tree/Dir/Inner.TXT] -> pass <Tree/Dir/Inner.TXT>\n";

// dj_internal_windows_size
//   constant: CLI11's FileSizeValidator(5) over dj_internal_windows_names, on
// Windows.
static const char dj_internal_windows_size[] =
    "desc <File size at least 5 bytes>\n"
    "[tree\\file10] -> pass <tree\\file10>\n"
    "[tree\\dir] -> fail <Error getting file size: Is a directory>\n"
    "[tree\\dir\\inner.txt] -> fail <File size 1 bytes is less than minimum 5 "
    "bytes>\n"
    "[tree\\dir\\] -> fail <Error getting file size: Is a directory>\n"
    "[tree\\missing] -> fail <File does not exist: tree\\missing>\n"
    "[TREE/FILE10] -> pass <TREE/FILE10>\n"
    "[tree/DIR] -> fail <Error getting file size: Is a directory>\n"
    "[Tree/Dir/Inner.TXT] -> fail <File size 1 bytes is less than minimum 5 "
    "bytes>\n";

// dj_internal_named_file
//   constant: CLI11's ExistingFile over dj_internal_utf8_names, on POSIX.
static const char dj_internal_named_file[] =
    "desc <FILE>\n"
    "[tree/\xc3\xa9t\xc3\xa9.txt] -> pass <tree/\xc3\xa9t\xc3\xa9.txt>\n";

// dj_internal_named_dir
//   constant: CLI11's ExistingDirectory over dj_internal_utf8_names, on POSIX.
static const char dj_internal_named_dir[] =
    "desc <DIR>\n"
    "[tree/\xc3\xa9t\xc3\xa9.txt] -> fail <Directory is actually a file: "
    "tree/\xc3\xa9t\xc3\xa9.txt>\n";

// dj_internal_named_path
//   constant: CLI11's ExistingPath over dj_internal_utf8_names, on POSIX.
static const char dj_internal_named_path[] =
    "desc <PATH(existing)>\n"
    "[tree/\xc3\xa9t\xc3\xa9.txt] -> pass <tree/\xc3\xa9t\xc3\xa9.txt>\n";

// dj_internal_named_none
//   constant: CLI11's NonexistentPath over dj_internal_utf8_names, on POSIX.
static const char dj_internal_named_none[] =
    "desc <PATH(non-existing)>\n"
    "[tree/\xc3\xa9t\xc3\xa9.txt] -> fail <Path already exists: "
    "tree/\xc3\xa9t\xc3\xa9.txt>\n";

// dj_internal_named_def
//   constant: CLI11's FileOnDefaultPath("tree/dir") over
// dj_internal_utf8_names, on POSIX.
static const char dj_internal_named_def[] =
    "desc <FILE>\n"
    "[tree/\xc3\xa9t\xc3\xa9.txt] -> pass <tree/\xc3\xa9t\xc3\xa9.txt>\n";

// dj_internal_named_read
//   constant: CLI11's ReadPermissions over dj_internal_utf8_names, on POSIX.
static const char dj_internal_named_read[] =
    "desc <Path with read permission>\n"
    "[tree/\xc3\xa9t\xc3\xa9.txt] -> pass <tree/\xc3\xa9t\xc3\xa9.txt>\n";

// dj_internal_named_write
//   constant: CLI11's WritePermissions over dj_internal_utf8_names, on POSIX.
static const char dj_internal_named_write[] =
    "desc <Path with write permission>\n"
    "[tree/\xc3\xa9t\xc3\xa9.txt] -> pass <tree/\xc3\xa9t\xc3\xa9.txt>\n";

// dj_internal_named_exec
//   constant: CLI11's ExecPermissions over dj_internal_utf8_names, on POSIX.
static const char dj_internal_named_exec[] =
    "desc <Path with exec permission>\n"
    "[tree/\xc3\xa9t\xc3\xa9.txt] -> pass <tree/\xc3\xa9t\xc3\xa9.txt>\n";

// dj_internal_named_size
//   constant: CLI11's FileSizeValidator(5) over dj_internal_utf8_names, on
// POSIX.
static const char dj_internal_named_size[] =
    "desc <File size at least 5 bytes>\n"
    "[tree/\xc3\xa9t\xc3\xa9.txt] -> pass <tree/\xc3\xa9t\xc3\xa9.txt>\n";

// dj_tests_arg_path_expected
//   struct: one validator's transcript expected over a set of names, and
// the name a mismatch is printed under.
struct dj_tests_arg_path_expected
{
    const char* name;
    const char* text;
};

// dj_internal_system_posix
//   constant: the transcripts over dj_internal_posix_names, in the order
// d_internal_path_every runs the validators: a link followed to what it
// names, a broken one nothing, a FIFO and a device files without a size, a
// file of mode 000 without any permission, and a backslash part of a name.
static const struct dj_tests_arg_path_expected dj_internal_system_posix[] =
{
    { "POSIX_FILE",  dj_internal_posix_file  },
    { "POSIX_DIR",   dj_internal_posix_dir   },
    { "POSIX_PATH",  dj_internal_posix_path  },
    { "POSIX_NONE",  dj_internal_posix_none  },
    { "POSIX_DEF",   dj_internal_posix_def   },
    { "POSIX_READ",  dj_internal_posix_read  },
    { "POSIX_WRITE", dj_internal_posix_write },
    { "POSIX_EXEC",  dj_internal_posix_exec  },
    { "POSIX_SIZE",  dj_internal_posix_size  }
};

// dj_internal_system_windows
//   constant: the transcripts over dj_internal_windows_names, in the same
// order, as CLI11 for Windows answers: a backslash separates, and case is
// ignored.
static const struct dj_tests_arg_path_expected dj_internal_system_windows[] =
{
    { "WINDOWS_FILE",  dj_internal_windows_file  },
    { "WINDOWS_DIR",   dj_internal_windows_dir   },
    { "WINDOWS_PATH",  dj_internal_windows_path  },
    { "WINDOWS_NONE",  dj_internal_windows_none  },
    { "WINDOWS_DEF",   dj_internal_windows_def   },
    { "WINDOWS_READ",  dj_internal_windows_read  },
    { "WINDOWS_WRITE", dj_internal_windows_write },
    { "WINDOWS_EXEC",  dj_internal_windows_exec  },
    { "WINDOWS_SIZE",  dj_internal_windows_size  }
};

// dj_internal_named
//   constant: the transcripts over dj_internal_utf8_names, in the same order,
// as CLI11 answers on POSIX, and as every validator here answers on every
// system. CLI11 built for Windows finds the file in its existence checks, which
// widen the name from UTF-8, but not in its permission and size checks, which
// hand std::filesystem the name narrow, to be read in the ANSI code page: there
// those four say "Path does not exist: tree/été.txt" and "File does not exist:
// tree/été.txt" (ISSUES 26).
static const struct dj_tests_arg_path_expected dj_internal_named[] =
{
    { "NAMED_FILE",  dj_internal_named_file  },
    { "NAMED_DIR",   dj_internal_named_dir   },
    { "NAMED_PATH",  dj_internal_named_path  },
    { "NAMED_NONE",  dj_internal_named_none  },
    { "NAMED_DEF",   dj_internal_named_def   },
    { "NAMED_READ",  dj_internal_named_read  },
    { "NAMED_WRITE", dj_internal_named_write },
    { "NAMED_EXEC",  dj_internal_named_exec  },
    { "NAMED_SIZE",  dj_internal_named_size  }
};

// dj_internal_p_file_dir
//   constant: CLI11's `--f tree/dir`, the option bound to text and checked
// by ExistingFile.
static const char dj_internal_p_file_dir[] =
    "ERR ValidationError 105: --f: File is actually a directory: tree/dir\n"
    "cmd app n=1 miss=[] subs=[] order=[--f]\n"
    "opt --f n=1 res=[tree/dir]\n"
    "value []\n";

// dj_internal_p_file
//   constant: CLI11's `--f tree/file10`, to the same option.
static const char dj_internal_p_file[] =
    "cmd app n=1 miss=[] subs=[] order=[--f]\n"
    "opt --f n=1 res=[tree/file10]\n"
    "value [tree/file10]\n";

// dj_internal_p_default
//   constant: CLI11's `--d inner.txt`, the option bound to text and
// transformed by FileOnDefaultPath("tree/dir").
static const char dj_internal_p_default[] =
    "cmd app n=1 miss=[] subs=[] order=[--d]\n"
    "opt --d n=1 res=[tree/dir/inner.txt]\n"
    "value [tree/dir/inner.txt]\n";

// dj_internal_p_default_missing
//   constant: CLI11's `--d nope.txt`, to the same option.
static const char dj_internal_p_default_missing[] =
    "ERR ValidationError 105: --d: File does not exist: nope.txt\n"
    "cmd app n=1 miss=[] subs=[] order=[--d]\n"
    "opt --d n=1 res=[nope.txt]\n"
    "value []\n";

// dj_internal_p_directory
//   constant: CLI11's `--o tree/dir`, the option bound to text and checked
// by ExistingDirectory.
static const char dj_internal_p_directory[] =
    "cmd app n=1 miss=[] subs=[] order=[--o]\n"
    "opt --o n=1 res=[tree/dir]\n"
    "value [tree/dir]\n";

// dj_internal_p_directory_file
//   constant: CLI11's `--o tree/file10`, to the same option.
static const char dj_internal_p_directory_file[] =
    "ERR ValidationError 105: --o: Directory is actually a file: tree/file10\n"
    "cmd app n=1 miss=[] subs=[] order=[--o]\n"
    "opt --o n=1 res=[tree/file10]\n"
    "value []\n";

// FILE_OPTION
//   constant: CLI11's `add_option("--f", text)`, checked.
static const struct dj_tests_arg_checked FILE_OPTION =
{
    "--f",
    D_ARG_BUILTIN_STRING,
    false
};

// DEFAULT_OPTION
//   constant: CLI11's `add_option("--d", text)`, transformed.
static const struct dj_tests_arg_checked DEFAULT_OPTION =
{
    "--d",
    D_ARG_BUILTIN_STRING,
    true
};

// DIRECTORY_OPTION
//   constant: CLI11's `add_option("--o", text)`, checked.
static const struct dj_tests_arg_checked DIRECTORY_OPTION =
{
    "--o",
    D_ARG_BUILTIN_STRING,
    false
};

#if (D_TESTS_ARG_FILES_POSIX == 1)

/**
 * @brief Makes the part of the tree only POSIX has: links to a file, to a
 *        directory and to nothing, a FIFO, and a file of mode 000.
 *
 * @param[in,out] _files  the scratch directory, which holds the rest of the
 *                        tree.
 * @return whether everything was made.
 */
static bool
d_internal_path_posix_tree(
    struct dj_tests_arg_files* _files
)
{
    (void)d_tests_arg_files_link(_files,
                                 "tree/link_file",
                                 "file10");
    (void)d_tests_arg_files_link(_files,
                                 "tree/link_dir",
                                 "dir");
    (void)d_tests_arg_files_link(_files,
                                 "tree/broken",
                                 "nowhere");
    (void)d_tests_arg_files_fifo(_files,
                                 "tree/fifo");
    (void)d_tests_arg_files_file(_files,
                                 "tree/noperm",
                                 "12345");
    (void)d_tests_arg_files_mode(_files,
                                 "tree/noperm",
                                 0000u);

    return !_files->failed;
}

#else

/**
 * @brief Makes nothing: the system has no part of the tree only POSIX has.
 *
 * @param[in,out] _files  the scratch directory.
 * @return whether the rest of the tree was made.
 */
static bool
d_internal_path_posix_tree(
    struct dj_tests_arg_files* _files
)
{
    return !_files->failed;
}

#endif  // D_TESTS_ARG_FILES_POSIX

/**
 * @brief Enters a scratch directory and makes the tree in it.
 *
 * @param[out] _files  the scratch directory, to be left with
 *                     d_tests_arg_files_leave whatever this returns.
 * @return whether the whole tree was made.
 *
 * The modes are set whatever the process's umask would have made them, so
 * that every run asks about the same bits.
 */
static bool
d_internal_path_enter(
    struct dj_tests_arg_files* _files
)
{
    // a directory to work in
    if (!d_tests_arg_files_enter(_files))
    {
        return false;
    }

    static const char UTF8_FILE[] = "tree/\xc3\xa9t\xc3\xa9.txt";

    (void)d_tests_arg_files_folder(_files,
                                   "tree");
    (void)d_tests_arg_files_folder(_files,
                                   "tree/dir");
    (void)d_tests_arg_files_file(_files,
                                 "tree/file0",
                                 "");
    (void)d_tests_arg_files_file(_files,
                                 "tree/file10",
                                 "0123456789");
    (void)d_tests_arg_files_file(_files,
                                 "tree/dir/inner.txt",
                                 "x");
    (void)d_tests_arg_files_file(_files,
                                 "tree/exec",
                                 "#!/bin/sh\n");
    (void)d_tests_arg_files_file(_files,
                                 "tree/ro",
                                 "ro");
    (void)d_tests_arg_files_file(_files,
                                 UTF8_FILE,
                                 "abcdef");
    (void)d_tests_arg_files_mode(_files,
                                 "tree/file0",
                                 0644u);
    (void)d_tests_arg_files_mode(_files,
                                 "tree/file10",
                                 0644u);
    (void)d_tests_arg_files_mode(_files,
                                 "tree/dir/inner.txt",
                                 0644u);
    (void)d_tests_arg_files_mode(_files,
                                 "tree/exec",
                                 0755u);
    (void)d_tests_arg_files_mode(_files,
                                 "tree/ro",
                                 0444u);
    (void)d_tests_arg_files_mode(_files,
                                 UTF8_FILE,
                                 0755u);

    return d_internal_path_posix_tree(_files);
}

/**
 * @brief Runs a validator over dj_internal_portable and compares its transcript
 *        with the one expected.
 *
 * @param[in] _what       what the transcript is, for a printed mismatch.
 * @param[in] _validator  the validator, consumed.
 * @param[in] _expected   the transcript expected.
 * @return whether the transcript was as expected.
 */
static bool
d_internal_path_portable(
    const char*             _what,
    struct dj_arg_validator _validator,
    const char*             _expected
)
{
    return d_tests_arg_holds(_what,
                             _validator,
                             dj_internal_portable,
                             PORTABLE_COUNT,
                             _expected);
}

/**
 * @brief Runs every validator over names, in turn, and compares each
 *        transcript with the one expected of it.
 *
 * @param[in] _names     the names.
 * @param[in] _count     how many.
 * @param[in] _expected  the transcripts expected, one for each validator,
 *                       in the order the validators run.
 * @return whether every transcript was as expected.
 *
 * The validators are ExistingFile, ExistingDirectory, ExistingPath,
 * NonexistentPath, FileOnDefaultPath("tree/dir"), the three permission
 * checks and FileSizeValidator(5), as the reference ran them; each is
 * compared on its own, so that every mismatch is printed.
 */
static bool
d_internal_path_every(
    const char* const*                       _names,
    size_t                                   _count,
    const struct dj_tests_arg_path_expected* _expected
)
{
    struct dj_arg_validator validators[] =
    {
        d_arg_validator_existing_file(),
        d_arg_validator_existing_directory(),
        d_arg_validator_existing_path(),
        d_arg_validator_nonexistent_path(),
        d_arg_validator_file_on_default_path("tree/dir",
                                             true),
        d_arg_validator_read_permissions(),
        d_arg_validator_write_permissions(),
        d_arg_validator_exec_permissions(),
        d_arg_validator_file_size(5u,
                                  0u)
    };
    const size_t count = D_ARRAY_COUNT(validators);
    bool         all   = true;

    // each validator against its own transcript
    for (size_t index = 0u; index < count; ++index)
    {
        all = ( (d_tests_arg_holds(_expected[index].name,
                                   validators[index],
                                   _names,
                                   _count,
                                   _expected[index].text)) &&
                (all) );
    }

    return all;
}

/**
 * @brief Whether a path validator completes as the kind expected.
 *
 * @param[in] _validator  the validator, consumed.
 * @param[in] _kind       the kind: D_ARG_VALIDATOR_PATH, alone or with
 *                        D_ARG_VALIDATOR_DIRECTORY.
 * @return whether its completion flags are the kind.
 */
static bool
d_internal_path_kind(
    struct dj_arg_validator _validator,
    unsigned int            _kind
)
{
    return (d_tests_arg_kind_of(_validator) == _kind);
}

/**
 * @brief Whether a copy of FileOnDefaultPath("tree/dir") judges as the
 *        original once the original is gone.
 *
 * @return whether the copy was made and its transcript over
 *         dj_internal_portable is dj_internal_s_def.
 */
static bool
d_internal_path_copied(void)
{
    struct dj_arg_validator       original =
        d_arg_validator_file_on_default_path("tree/dir",
                                             true);
    const struct dj_arg_validator copy     = d_arg_validator_copy(&original);
    const bool                    made     = (copy.status == D_ARG_OK);

    d_arg_validator_release(&original);

    return ( (d_internal_path_portable("S_DEF",
                                       copy,
                                       dj_internal_s_def)) &&
             (made) );
}

/**
 * @brief Runs checks in a scratch directory holding the tree, which is
 *        removed afterwards whatever they found.
 *
 * @param[in] _checks  the checks, run with the tree as the working
 *                     directory's.
 * @return whether the tree was made and the checks held.
 */
static bool
d_internal_path_in_tree(
    bool (*_checks)(void)
)
{
    struct dj_tests_arg_files files = { 0 };
    const bool                held  = ( (d_internal_path_enter(&files)) &&
                                        (_checks()) );

    d_tests_arg_files_leave(&files);

    return held;
}

/**
 * @brief The existence checks over dj_internal_portable.
 *
 * @return whether each transcript was CLI11's.
 */
static bool
d_internal_path_check_existence(void)
{
    const bool file   =
        d_internal_path_portable("E_FILE",
                                 d_arg_validator_existing_file(),
                                 dj_internal_e_file);
    const bool folder =
        d_internal_path_portable("E_DIR",
                                 d_arg_validator_existing_directory(),
                                 dj_internal_e_dir);
    const bool path   =
        d_internal_path_portable("E_PATH",
                                 d_arg_validator_existing_path(),
                                 dj_internal_e_path);
    const bool none   =
        d_internal_path_portable("E_NONE",
                                 d_arg_validator_nonexistent_path(),
                                 dj_internal_e_none);

    return ( (file)    &&
             (folder)  &&
             (path)    &&
             (none) );
}

/**
 * @brief FileOnDefaultPath under its four default paths, over
 *        dj_internal_portable.
 *
 * @return whether each transcript was CLI11's.
 */
static bool
d_internal_path_check_search(void)
{
    const bool plain = d_internal_path_portable(
                           "S_DEF",
                           d_arg_validator_file_on_default_path("tree/dir",
                                                                true),
                           dj_internal_s_def);
    const bool quiet = d_internal_path_portable(
                           "S_DEF2",
                           d_arg_validator_file_on_default_path("tree/dir/",
                                                                false),
                           dj_internal_s_def2);
    const bool empty =
        d_internal_path_portable("S_DEF3",
                                 d_arg_validator_file_on_default_path("",
                                                                      true),
                                 dj_internal_s_def3);
    const bool back  =
        d_internal_path_portable("S_DEF4",
                                 d_arg_validator_file_on_default_path("tree\\",
                                                                      true),
                                 dj_internal_s_def4);

    return ( (plain)  &&
             (quiet)  &&
             (empty)  &&
             (back) );
}

/**
 * @brief The permission checks over dj_internal_portable, execution as the
 *        system grants it.
 *
 * @return whether each transcript was CLI11's on this system.
 */
static bool
d_internal_path_check_permissions(void)
{
    const char* const exec  = (D_TESTS_ARG_FILES_WINDOWS == 1)
                              ? dj_internal_r_exec_windows
                              : dj_internal_r_exec;
    const bool        read  =
        d_internal_path_portable("R_READ",
                                 d_arg_validator_read_permissions(),
                                 dj_internal_r_read);
    const bool        write =
        d_internal_path_portable("R_WRITE",
                                 d_arg_validator_write_permissions(),
                                 dj_internal_r_write);
    const bool        run   =
        d_internal_path_portable("R_EXEC",
                                 d_arg_validator_exec_permissions(),
                                 exec);

    return ( (read)   &&
             (write)  &&
             (run) );
}

/**
 * @brief The size checks over dj_internal_portable.
 *
 * @return whether each transcript was CLI11's.
 */
static bool
d_internal_path_check_size(void)
{
    const bool least   = d_internal_path_portable("Z_SIZE",
                                                  d_arg_validator_file_size(5u,
                                                                            0u),
                                                  dj_internal_z_size);
    const bool between = d_internal_path_portable("Z_SIZE2",
                                                  d_arg_validator_file_size(1u,
                                                                            9u),
                                                  dj_internal_z_size2);
    const bool filled  =
        d_internal_path_portable("Z_NONEMPTY",
                                 d_arg_validator_non_empty_file(),
                                 dj_internal_z_nonempty);

    return ( (least)    &&
             (between)  &&
             (filled) );
}

/**
 * @brief Every validator over the names whose answer is this system's own.
 *
 * @return whether the transcript was CLI11's on this system.
 */
static bool
d_internal_path_check_system(void)
{
    const bool               windows = (D_TESTS_ARG_FILES_WINDOWS == 1);
    const char* const* const names   = (windows)
                                       ? dj_internal_windows_names
                                       : dj_internal_posix_names;
    const size_t             count   = (windows)
                                       ? (D_ARRAY_COUNT(
                                              dj_internal_windows_names))
                                       : (D_ARRAY_COUNT(
                                              dj_internal_posix_names));

    const struct dj_tests_arg_path_expected* const expected =
        (windows)
        ? dj_internal_system_windows
        : dj_internal_system_posix;

    return d_internal_path_every(names,
                                 count,
                                 expected);
}

/**
 * @brief Every validator over the name that is UTF-8.
 *
 * @return whether the transcript was the one every system gives.
 */
static bool
d_internal_path_check_utf8(void)
{
    return d_internal_path_every(dj_internal_utf8_names,
                                 D_ARRAY_COUNT(dj_internal_utf8_names),
                                 dj_internal_named);
}

/**
 * @brief The checks on options in a parse.
 *
 * @return whether each transcript was CLI11's.
 */
static bool
d_internal_path_check_parses(void)
{
    const bool dir     = d_tests_arg_validates(&FILE_OPTION,
                                               d_arg_validator_existing_file(),
                                               "tree/dir",
                                               dj_internal_p_file_dir);
    const bool file    = d_tests_arg_validates(&FILE_OPTION,
                                               d_arg_validator_existing_file(),
                                               "tree/file10",
                                               dj_internal_p_file);
    const bool found   =
        d_tests_arg_validates(&DEFAULT_OPTION,
                              d_arg_validator_file_on_default_path("tree/dir",
                                                                   true),
                              "inner.txt",
                              dj_internal_p_default);
    const bool missing =
        d_tests_arg_validates(&DEFAULT_OPTION,
                              d_arg_validator_file_on_default_path("tree/dir",
                                                                   true),
                              "nope.txt",
                              dj_internal_p_default_missing);
    const bool folder  =
        d_tests_arg_validates(&DIRECTORY_OPTION,
                              d_arg_validator_existing_directory(),
                              "tree/dir",
                              dj_internal_p_directory);
    const bool other   =
        d_tests_arg_validates(&DIRECTORY_OPTION,
                              d_arg_validator_existing_directory(),
                              "tree/file10",
                              dj_internal_p_directory_file);

    return ( (dir)      &&
             (file)     &&
             (found)    &&
             (missing)  &&
             (folder)   &&
             (other) );
}


//==============================================================================
// 1.  EXISTENCE AND SEARCH
//==============================================================================

/*
d_tests_arg_path_existence
  CLI11's ExistingFile, ExistingDirectory, ExistingPath and NonexistentPath.
  Tests the following:
  - described as "FILE", "DIR", "PATH(existing)" and "PATH(non-existing)"
  - anything that exists and is not a directory counts as a file; a final
    separator names the directory, and a doubled one is one
  - each refusal with CLI11's message, "File name is missing." for the
    empty name among them
  - a passing name stands as it was given
*/
bool
d_tests_arg_path_existence(void)
{
    return d_internal_path_in_tree(d_internal_path_check_existence);
}

/*
d_tests_arg_path_search
  CLI11's FileOnDefaultPath, under four default paths.
  Tests the following:
  - a name that exists stands, directory or not
  - one that does not is tried again under the default path, joined with
    `/` unless the path is empty or ends in `/` or `\`, and replaced when
    that names a file
  - one found in neither place is refused with "File does not exist:
    <name>", or stands when errors are not returned
*/
bool
d_tests_arg_path_search(void)
{
    return d_internal_path_in_tree(d_internal_path_check_search);
}


//==============================================================================
// 2.  PERMISSIONS AND SIZE
//==============================================================================

/*
d_tests_arg_path_permissions
  CLI11's ReadPermissions, WritePermissions and ExecPermissions.
  Tests the following:
  - a name that does not exist refused with "Path does not exist: <name>"
  - one whose bits grant the access to no one refused with "Path does not
    have required permissions: <name>": a read-only file's write, and on
    POSIX a file's execution without an execute bit
  - on Windows everything that exists may be read and executed, and
    written unless read-only
*/
bool
d_tests_arg_path_permissions(void)
{
    return d_internal_path_in_tree(d_internal_path_check_permissions);
}

/*
d_tests_arg_path_size
  CLI11's FileSizeValidator with a minimum, with a minimum and a maximum,
and NonEmptyFile.
  Tests the following:
  - described as "File size at least <min> bytes", or "File size between
    <min> and <max> bytes"
  - a smaller file refused with "File size <size> bytes is less than
    minimum <min> bytes", a larger one with "File size <size> bytes exceeds
    maximum <max> bytes"
  - a directory refused with "Error getting file size: Is a directory",
    and a name that does not exist with "File does not exist: <name>"
*/
bool
d_tests_arg_path_size(void)
{
    return d_internal_path_in_tree(d_internal_path_check_size);
}


//==============================================================================
// 3.  NAMES
//==============================================================================

/*
d_tests_arg_path_system
  The names whose answer is the system's own, through every validator.
  Tests the following:
  - on POSIX: a link to a file is the file, one to a directory the
    directory, and a broken one nothing; a FIFO and a device are files
    without a size, "Error getting file size: Operation not supported"; a
    file of mode 000 has no permission, whoever asks; a backslash is part
    of a name
  - on Windows: a backslash separates, at the end too, and names are
    matched without regard to case
*/
bool
d_tests_arg_path_system(void)
{
    return d_internal_path_in_tree(d_internal_path_check_system);
}

/*
d_tests_arg_path_utf8
  A file whose name is UTF-8, through every validator.
  Tests the following:
  - each validator reads the name as the file's, the permission and size
    checks too, on every system: on Windows the name is widened from UTF-8
    for each of them
*/
bool
d_tests_arg_path_utf8(void)
{
    return d_internal_path_in_tree(d_internal_path_check_utf8);
}


//==============================================================================
// 4.  CONSTRUCTION AND COMPLETION
//==============================================================================

/*
d_tests_arg_path_construction
  What cannot be made, what each completes as, and a copy.
  Tests the following:
  - FileOnDefaultPath of no path is a failed validator holding
    D_ARG_ERROR_BAD_ARGUMENT, which runs as that error
  - every path validator completes as a path, ExistingDirectory as a
    directory
  - a copy of FileOnDefaultPath owns its default path: it judges as the
    original once the original is gone
*/
bool
d_tests_arg_path_construction(void)
{
    const unsigned int path   = D_ARG_VALIDATOR_PATH;
    const bool         copied = d_internal_path_in_tree(d_internal_path_copied);

    return ( (copied)                                                  &&
             (d_tests_arg_runs_as(
                  d_arg_validator_file_on_default_path(NULL,
                                                       true),
                  "x",
                  D_ARG_ERROR_BAD_ARGUMENT))                           &&
             (d_internal_path_kind(d_arg_validator_existing_file(),
                                   path))                              &&
             (d_internal_path_kind(d_arg_validator_existing_directory(),
                                   path | D_ARG_VALIDATOR_DIRECTORY))  &&
             (d_internal_path_kind(d_arg_validator_existing_path(),
                                   path))                              &&
             (d_internal_path_kind(d_arg_validator_nonexistent_path(),
                                   path))                              &&
             (d_internal_path_kind(
                  d_arg_validator_file_on_default_path("tree",
                                                       true),
                  path))                                               &&
             (d_internal_path_kind(d_arg_validator_read_permissions(),
                                   path))                              &&
             (d_internal_path_kind(d_arg_validator_write_permissions(),
                                   path))                              &&
             (d_internal_path_kind(d_arg_validator_exec_permissions(),
                                   path))                              &&
             (d_internal_path_kind(d_arg_validator_non_empty_file(),
                                   path)) );
}


//==============================================================================
// 5.  IN A PARSE
//==============================================================================

/*
d_tests_arg_path_in_a_parse
  The path checks on options, as CLI11 adds them.
  Tests the following:
  - a name a check refuses fails the parse with ValidationError, its
    message after the option's name, and the variable keeps its zero
  - a name a check passes reaches the variable as given
  - FileOnDefaultPath added by transform() replaces a name found under the
    default path, in the results and the variable
*/
bool
d_tests_arg_path_in_a_parse(void)
{
    return d_internal_path_in_tree(d_internal_path_check_parses);
}


//==============================================================================
// 6.  THE SUITE
//==============================================================================

// d_tests_arg_path
//   constant: the suite, in the header's order.
const struct dj_tests_section d_tests_arg_path[] =
{
    { "arg_path_existence",
      d_tests_arg_path_existence },
    { "arg_path_search",
      d_tests_arg_path_search },
    { "arg_path_permissions",
      d_tests_arg_path_permissions },
    { "arg_path_size",
      d_tests_arg_path_size },
    { "arg_path_system",
      d_tests_arg_path_system },
    { "arg_path_utf8",
      d_tests_arg_path_utf8 },
    { "arg_path_construction",
      d_tests_arg_path_construction },
    { "arg_path_in_a_parse",
      d_tests_arg_path_in_a_parse }
};

// d_tests_arg_path_count
//   constant: how many sections the table above holds.
const size_t d_tests_arg_path_count =
    D_ARRAY_COUNT(d_tests_arg_path);


#endif  // D_INTERNAL_ARG_PARSER_PATH_VALIDATORS
