#*******************************************************************************
# djinterp [tools]                                               run_sheet.cmake
#
# The sheet made of sentences is what its sentences make: dsheet run on
# res/sheets/c_style_en.txt must print res/sheets/c_style_en.dss, line for
# line. The sheet is kept beside its sentences so that dcheck needs no desc to
# read it; this is what says the two still agree.
#   The two are compared without their carriage returns, which a program's
# output has on Windows and a kept file may not.
#
#   usage:  cmake -DDSHEET=<dsheet> -DROOT=<repository root>
#                 [-DLAUNCHER=<a program to run it with>] -P run_sheet.cmake
#           LAUNCHER is for a build made for another system: what runs its
#           programs on this one
#   exit:   0 when they are the same; otherwise an error, with how to make the
#           sheet again
#
# path:      /build/cmake/config/testing/djinterp/tools/dawk/run_sheet.cmake
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
#                                                            revised: 2026.12.27
#*******************************************************************************
cmake_minimum_required(VERSION 3.16)

if( (NOT DEFINED DSHEET)  OR
    (NOT DEFINED ROOT) )
    message(FATAL_ERROR
            "usage: cmake -DDSHEET=<dsheet> -DROOT=<repository root> "
            "-P run_sheet.cmake")
endif()

if(NOT EXISTS "${DSHEET}")
    message(FATAL_ERROR "run_sheet: no program at ${DSHEET}")
endif()

# a build for another system is run through what runs it here
set(_run "${DSHEET}")

if( (DEFINED LAUNCHER)  AND
    (NOT "${LAUNCHER}" STREQUAL "") )
    set(_run "${LAUNCHER}" "${DSHEET}")
endif()

set(_sentences "res/sheets/c_style_en.txt")
set(_sheet     "res/sheets/c_style_en.dss")

execute_process(
    COMMAND ${_run} "${_sentences}"
    WORKING_DIRECTORY "${ROOT}"
    OUTPUT_VARIABLE   _made
    ERROR_VARIABLE    _errors
    RESULT_VARIABLE   _status)

# a sentence that is no rule is named with its line, and why
if(NOT _status EQUAL 0)
    message(FATAL_ERROR
            "FAIL sheet: dsheet ${_sentences} ended with ${_status}\n"
            "${_errors}")
endif()

file(READ "${ROOT}/${_sheet}" _kept)
string(REPLACE "\r" "" _made "${_made}")
string(REPLACE "\r" "" _kept "${_kept}")

if(NOT "${_made}" STREQUAL "${_kept}")
    message(FATAL_ERROR
            "FAIL sheet: ${_sheet} is not what ${_sentences} makes: "
            "dsheet ${_sentences} ${_sheet} makes it again")
endif()

message("sheet: ${_sheet} is what ${_sentences} makes")
