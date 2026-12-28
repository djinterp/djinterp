# =============================================================================
# djinterp - build/cmake/djinterp/dtest_wrap.cmake
#
#   dtest_wrap_libc: routes a test program's calls of the C library's time
# functions through dtime's time source, so a test's clock (DTest's
# c/test_clock.h) reaches code that calls them directly, and its file calls
# through dio's fault hook, so a test's faults (c/test_fault.h) do. It links
# djinterp_c_test_wrap (modules/test/c/test_wrap.c and test_wrap_files.c)
# and has the link wrap each call (GNU ld's and lld's --wrap), and defines
# D_TEST_WRAPPED_TIME 1 and D_TEST_WRAPPED_FILES 1 for the program's sources
# as it wraps each set (c/test_wrap.h). Only on an ELF system: elsewhere it
# says so and leaves the program as it is, its calls the C library's.
#
#   dtest_wrap_libc(TARGET
#       [TIME]   clock_gettime, gettimeofday, time, timespec_get, nanosleep,
#                clock_nanosleep, usleep and sleep
#       [FILES]) the opens, closes, reads, writes, seeks, syncs and
#                truncates of descriptors and streams, and the calls on
#                paths (DTEST_WRAP_FILE_CALLS); with neither, both
#
#   A wrap reaches the calls the program's own objects and static libraries
# make. The C library's calls inside itself, and a shared library's, stay
# the platform's, as do C++'s std::chrono clocks and streams.
# =============================================================================

# DTEST_WRAP_TIME_CALLS: the time calls the wrappers take, each wrapped
set(DTEST_WRAP_TIME_CALLS
    clock_gettime gettimeofday time timespec_get
    nanosleep clock_nanosleep usleep sleep)

# DTEST_WRAP_FILE_CALLS: the file calls the wrappers take, each wrapped; the
# *64 calls and the fortified reads are glibc's, and a wrap of a call no
# object makes changes nothing
set(DTEST_WRAP_FILE_CALLS
    open open64 openat openat64 creat creat64 close
    read pread pread64 write pwrite pwrite64 lseek lseek64
    fsync fdatasync ftruncate ftruncate64 truncate truncate64 dup dup2
    rename renameat unlink unlinkat remove mkdir rmdir
    fopen fopen64 fdopen fclose fread fwrite fflush fseek fseeko fseeko64
    fgets fputs
    __read_chk __pread_chk __pread64_chk __fread_chk __fgets_chk)

function(dtest_wrap_libc TARGET)
    cmake_parse_arguments(PARSE_ARGV 1 arg "TIME;FILES" "" "")

    # neither named: both
    if( (NOT arg_TIME) AND
        (NOT arg_FILES) )
        set(arg_TIME TRUE)
        set(arg_FILES TRUE)
    endif()

    # an ELF system only, where the linker wraps
    if( (NOT CMAKE_EXECUTABLE_FORMAT STREQUAL "ELF") OR
        (NOT TARGET djinterp_c_test_wrap) )
        message(STATUS
            "dtest_wrap_libc(${TARGET}): the C library's calls are wrapped "
            "only on an ELF system; ${TARGET} keeps the platform's")
        return()
    endif()

    set(calls "")
    set(wrapped "")

    if(arg_TIME)
        list(APPEND calls ${DTEST_WRAP_TIME_CALLS})
        list(APPEND wrapped D_TEST_WRAPPED_TIME=1)
    endif()

    if(arg_FILES)
        list(APPEND calls ${DTEST_WRAP_FILE_CALLS})
        list(APPEND wrapped D_TEST_WRAPPED_FILES=1)
    endif()

    list(TRANSFORM calls PREPEND "LINKER:--wrap=")
    target_link_options(${TARGET} PRIVATE ${calls})
    target_link_libraries(${TARGET} PRIVATE djinterp_c_test_wrap)
    target_compile_definitions(${TARGET} PRIVATE ${wrapped})
endfunction()
