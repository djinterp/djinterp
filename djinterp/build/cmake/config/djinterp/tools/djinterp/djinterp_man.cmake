#*******************************************************************************
# djinterp [tools]                                            djinterp_man.cmake
#
# djinterp(1), made in a script: the program's description, written by the
# program itself (help --format=json), then djman over it and the page's
# prose. With PAGE the page is written there, in mdoc; without it, djman
# checks the prose against the description and writes nothing, so that the
# prose names no command, option or setting the program does not have. The
# program runs with a home of its own, so that no user's settings file is
# read, and the page is dated by SOURCE_DATE_EPOCH where it is set.
#
#     cmake -DDJINTERP=PROGRAM -DDJMAN=DJMAN -DPROSE=PROSE
#           -DDESCRIPTION=FILE [-DPAGE=FILE] -P djinterp_man.cmake
#
#
# path:      /build/cmake/config/djinterp/tools/djinterp/djinterp_man.cmake
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.22
#*******************************************************************************
cmake_minimum_required(VERSION 3.16)

foreach(_needed IN ITEMS DJINTERP DJMAN PROSE DESCRIPTION)
    if("${${_needed}}" STREQUAL "")
        message(FATAL_ERROR "djinterp_man: ${_needed} is required")
    endif()
endforeach()

# a home of the script's own, beside the description
get_filename_component(_folder "${DESCRIPTION}" DIRECTORY)
set(_home "${_folder}/man_home")
file(MAKE_DIRECTORY "${_home}")
set(ENV{HOME}            "${_home}")
set(ENV{XDG_CONFIG_HOME} "${_home}")
set(ENV{APPDATA}         "${_home}")

# the program's description, as it writes it
execute_process(COMMAND         "${DJINTERP}" help --format=json
                OUTPUT_FILE     "${DESCRIPTION}"
                ERROR_VARIABLE  _errors
                RESULT_VARIABLE _status)

if(NOT _status EQUAL 0)
    message(FATAL_ERROR "djinterp_man: help --format=json ended with "
                        "${_status}: ${_errors}")
endif()

# the page, or the prose checked against the description
if("${PAGE}" STREQUAL "")
    set(_mode --check)
else()
    set(_mode -o "${PAGE}")
endif()

execute_process(COMMAND         "${DJMAN}" --spans=forms,markup ${_mode}
                                "${DESCRIPTION}" "${PROSE}"
                OUTPUT_VARIABLE _said
                ERROR_VARIABLE  _errors
                RESULT_VARIABLE _status)

if(NOT _status EQUAL 0)
    message(FATAL_ERROR "djinterp_man: djman ended with ${_status}:\n"
                        "${_said}${_errors}")
endif()
