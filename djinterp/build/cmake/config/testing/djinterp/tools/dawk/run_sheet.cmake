#*******************************************************************************
# djinterp [tools]                                               run_sheet.cmake
#
# The C sheet is what its sentences make: dsheet run on
# res/sheets/c_style_en.txt must print res/sheets/c_style.dss, line for line.
# The sheet is kept beside its sentences so that dcheck needs no desc to read
# it; this is what says the two still agree, and that no one edited the sheet
# in the sentences' place.
#   And dsheet itself, over tests/dawk/sheet: said_en.txt, which has each kind
# of line a file of sentences may have, must make said.dss; and of
# said_refused.txt each line that is refused must be named, with why, as
# said_refused.txt.expected has it, and no sheet made. What their words are is
# in said_words.txt.
#   Each two are compared without their carriage returns, which a program's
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
#                                                            revised: 2027.01.01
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

# run_sheet_made(SENTENCES SHEET [--words FILE])
#   SHEET is what dsheet makes of SENTENCES, whose words are in FILE or beside
# them
function(run_sheet_made _sentences _sheet)
    execute_process(
        COMMAND ${_run} ${ARGN} "${_sentences}"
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
endfunction()

set(_words --words "tests/dawk/sheet/said_words.txt")

run_sheet_made("res/sheets/c_style_en.txt" "res/sheets/c_style.dss")
run_sheet_made("tests/dawk/sheet/said_en.txt" "tests/dawk/sheet/said.dss"
               ${_words})

# each line that is refused, and no sheet
set(_refused "tests/dawk/sheet/said_refused.txt")

execute_process(
    COMMAND ${_run} ${_words} "${_refused}"
    WORKING_DIRECTORY "${ROOT}"
    OUTPUT_VARIABLE   _made
    ERROR_VARIABLE    _errors
    RESULT_VARIABLE   _status)

file(READ "${ROOT}/${_refused}.expected" _kept)
string(REPLACE "\r" "" _errors "${_errors}")
string(REPLACE "\r" "" _kept "${_kept}")

if( (NOT _status EQUAL 1)        OR
    (NOT "${_made}" STREQUAL "") OR
    (NOT "${_errors}" STREQUAL "${_kept}") )
    message(FATAL_ERROR
            "FAIL sheet: dsheet ${_refused} ended with ${_status}, and said\n"
            "${_errors}where it should have said\n${_kept}")
endif()

message("sheet: each line of ${_refused} that is no rule is named, with why")
