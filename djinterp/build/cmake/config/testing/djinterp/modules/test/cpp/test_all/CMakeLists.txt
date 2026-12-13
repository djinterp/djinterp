# djinterp/test/test_all — the single-process umbrella exe (djinterp_tests_all).
#   Links the umbrella runner (this dir) + the 12 migrated suites' section TUs
# (tests/djinterp/modules/test/cpp and .../output) + the two util TUs the
# report's packaging needs at link (internal::compress_buffer /
# archive_create), with DTest's C library for C's event alphabet, which
# test_event's parity section holds to C++'s.  Emits one combined PDF.
# ctest -R djinterp_tests_all, or build the target.
set(_tests_dir     "${DJINTERP_TESTS_ROOT}/djinterp/modules/test/cpp")
set(_out_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/test/cpp/output")
set(_util_dir      "${DJINTERP_SRC_ROOT}/djinterp/cpp/util")

set(_all_src "")
foreach(_s test_common test_kind test_object test_tree test_session
           test_event test_traits test_defaults)
    file(GLOB _g CONFIGURE_DEPENDS "${_tests_dir}/${_s}_tests_*.cpp")
    list(APPEND _all_src ${_g})
endforeach()
# DTest's counter and timer, in the test module's util/
foreach(_s counter timer)
    file(GLOB _g CONFIGURE_DEPENDS
         "${_tests_dir}/util/${_s}/test_${_s}_tests_*.cpp")
    list(APPEND _all_src ${_g})
endforeach()
foreach(_s test_report)
    file(GLOB _g CONFIGURE_DEPENDS "${_out_tests_dir}/${_s}_tests_*.cpp")
    list(APPEND _all_src ${_g})
endforeach()
list(FILTER _all_src EXCLUDE REGEX "_tests_(runner|main)\\.cpp$")

djinterp_add_test_executable(djinterp_tests_all
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/tests_all_runner.cpp"
        ${_all_src}
        "${_util_dir}/compress/compress.cpp"  # internal::compress_buffer
        "${_util_dir}/archive/archive.cpp"    # internal::archive_create
    LIBRARIES
        djinterp_c_test                       # C's event alphabet
        djinterp_c_test_output                # C's report model, for parity
    INCLUDES
        "${DJINTERP_INC_ROOT}/djinterp/modules/test/cpp"
        "${DJINTERP_INC_ROOT}/djinterp/modules/test/cpp/output"
        "${_tests_dir}"
        "${_tests_dir}/util/counter"
        "${_tests_dir}/util/timer"
        "${_out_tests_dir}")
