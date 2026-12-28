# =============================================================================
# djinterp - build/cmake/djinterp/dtest_wrap.cmake
#
#   dtest_wrap_libc: routes a test program's calls of the C library's time
# functions through dtime's time source, so a test's clock (DTest's
# c/test_clock.h) reaches code that calls them directly. It links
# djinterp_c_test_wrap (modules/test/c/test_wrap.c) and has the link wrap
# each call (GNU ld's and lld's --wrap), and defines D_TEST_WRAPPED_TIME 1
# for the program's sources. Only on an ELF system: elsewhere it says so and
# leaves the program as it is, its calls the C library's.
#
#   dtest_wrap_libc(TARGET
#       [TIME])  clock_gettime, gettimeofday, time, timespec_get, nanosleep,
#                clock_nanosleep, usleep and sleep; the default
#
#   A wrap reaches the calls the program's own objects and static libraries
# make. The C library's calls inside itself, and a shared library's, stay
# the platform's, as do C++'s std::chrono clocks.
# =============================================================================

# DTEST_WRAP_TIME_CALLS: the time calls the wrappers take, each wrapped
set(DTEST_WRAP_TIME_CALLS
    clock_gettime gettimeofday time timespec_get
    nanosleep clock_nanosleep usleep sleep)

function(dtest_wrap_libc TARGET)
    cmake_parse_arguments(PARSE_ARGV 1 arg "TIME" "" "")

    # an ELF system only, where the linker wraps
    if( (NOT CMAKE_EXECUTABLE_FORMAT STREQUAL "ELF") OR
        (NOT TARGET djinterp_c_test_wrap) )
        message(STATUS
            "dtest_wrap_libc(${TARGET}): the C library's calls are wrapped "
            "only on an ELF system; ${TARGET} keeps the platform's")
        return()
    endif()

    set(calls ${DTEST_WRAP_TIME_CALLS})
    list(TRANSFORM calls PREPEND "LINKER:--wrap=")
    target_link_options(${TARGET} PRIVATE ${calls})
    target_link_libraries(${TARGET} PRIVATE djinterp_c_test_wrap)
    target_compile_definitions(${TARGET} PRIVATE D_TEST_WRAPPED_TIME=1)
endfunction()
