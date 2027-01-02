#*******************************************************************************
# djinterp [tools]                                                CMakeLists.txt
#
# A project outside djinterp's tree that uses it installed. It is given a
# prefix and knows nothing else of djinterp: run_install.cmake configures it,
# with find_package, and with pkg-config (DJINTERP_THROUGH_PKG_CONFIG).
#     consumer_c      C99: a call into each C library
#     consumer_cpp    C++17: the C++ library, the C ones, and headers alone
#     consumer_restd  C++98: re_std, with no library linked
#     consumer_whole  every object of every library in one program, which
#                     links only where each name a library calls is in one
#                     of them, and in no two
#   and where the build made math's library (math.cmake):
#     consumer_math   C++11: the expression language, compiled once
#     consumer_math_c C99: its calls for C, and the djin math
#
# path:      /tests/djinterp/tools/install/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.25
#*******************************************************************************
cmake_minimum_required(VERSION 3.21)
project(djinterp_consumer LANGUAGES C CXX)

include(CTest)

option(DJINTERP_THROUGH_PKG_CONFIG "use djinterp.pc, not find_package" OFF)

if (DJINTERP_THROUGH_PKG_CONFIG)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(DJINTERP REQUIRED IMPORTED_TARGET
                      "djinterp = ${DJINTERP_WANTED}")
    pkg_check_modules(DJINTERP_HEADERS REQUIRED IMPORTED_TARGET
                      djinterp-headers)
    set(_libraries PkgConfig::DJINTERP)
    set(_headers   PkgConfig::DJINTERP_HEADERS)
else()
    find_package(djinterp ${DJINTERP_WANTED} REQUIRED
                 COMPONENTS c_core c_desc cpp)
    # a component there is none of is not found, and says so
    find_package(djinterp ${DJINTERP_WANTED} QUIET
                 COMPONENTS c_no_such_library)
    if (djinterp_FOUND)
        message(FATAL_ERROR "djinterp has a component it does not have")
    endif()
    set(_libraries
        djinterp::c_desc
        djinterp::c_desc_of
        djinterp::c_dynload
        djinterp::c_interp
        djinterp::c_jit)
    set(_headers djinterp::headers)
endif()

add_executable(consumer_c consumer_c.c)
target_link_libraries(consumer_c PRIVATE ${_libraries})
set_target_properties(consumer_c PROPERTIES
    C_STANDARD 99
    C_STANDARD_REQUIRED ON)
add_test(NAME consumer_c COMMAND consumer_c)

add_executable(consumer_cpp consumer_cpp.cpp)
target_link_libraries(consumer_cpp PRIVATE ${_libraries})
if (TARGET djinterp::cpp)
    target_link_libraries(consumer_cpp PRIVATE djinterp::cpp)
endif()
set_target_properties(consumer_cpp PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF)
add_test(NAME consumer_cpp COMMAND consumer_cpp)

add_executable(consumer_restd consumer_restd.cpp)
target_link_libraries(consumer_restd PRIVATE ${_headers})
set_target_properties(consumer_restd PROPERTIES
    CXX_STANDARD 98
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF)
add_test(NAME consumer_restd COMMAND consumer_restd)

# math's library, where there is one: its target, or the knob its flags carry
set(_math "")
if (TARGET djinterp::cpp_math)
    set(_math djinterp::cpp_math)
elseif ("-DD_CFG_MATH_EXPR_COMPILED=1" IN_LIST DJINTERP_CFLAGS_OTHER)
    set(_math ${_libraries})
endif()
if (_math)
    add_executable(consumer_math consumer_math.cpp)
    target_link_libraries(consumer_math PRIVATE ${_math})
    set_target_properties(consumer_math PROPERTIES
        CXX_STANDARD 11
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF)
    add_test(NAME consumer_math COMMAND consumer_math)

    add_executable(consumer_math_c consumer_math_c.c)
    target_link_libraries(consumer_math_c PRIVATE ${_math})
    set_target_properties(consumer_math_c PROPERTIES
        C_STANDARD 99
        C_STANDARD_REQUIRED ON)
    # the library is C++: its target says so, and a .pc file has no word for it
    if (DJINTERP_THROUGH_PKG_CONFIG)
        set_target_properties(consumer_math_c PROPERTIES LINKER_LANGUAGE CXX)
    endif()
    add_test(NAME consumer_math_c COMMAND consumer_math_c)
endif()

# whole archives, each once, then the same libraries as any program links
# them, for what they link outside
if (NOT DJINTERP_THROUGH_PKG_CONFIG AND UNIX)
    set(_all   "")
    set(_whole "")
    set(_names cpp c_core c_crypto c_desc c_desc_of c_document c_dynload
               c_filesys c_interp c_jit c_parse c_parsegen c_pdf c_runtime
               c_sync c_test c_test_output c_test_sync)
    if (TARGET djinterp::cpp_math)
        list(APPEND _names cpp_math)
    endif()
    foreach (_name IN LISTS _names)
        list(APPEND _all djinterp::${_name})
        if (APPLE)
            list(APPEND _whole
                 "-Wl,-force_load,$<TARGET_FILE:djinterp::${_name}>")
        else()
            list(APPEND _whole "$<TARGET_FILE:djinterp::${_name}>")
        endif()
    endforeach()
    if (NOT APPLE)
        set(_whole -Wl,--whole-archive ${_whole} -Wl,--no-whole-archive)
    endif()
    add_executable(consumer_whole consumer_whole.cpp)
    target_link_libraries(consumer_whole PRIVATE ${_whole} ${_all})
    add_test(NAME consumer_whole COMMAND consumer_whole)
endif()
