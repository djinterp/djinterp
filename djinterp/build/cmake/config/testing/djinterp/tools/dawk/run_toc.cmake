#*******************************************************************************
# djinterp [tools]                                                 run_toc.cmake
#
# dcheck --toc --fix, which holds a header's table of contents to its
# headings, against the files it should leave.
#   tests/dawk/toc/data/before holds headers in each case the tool tells
# apart: a table that agrees, one that leaves headings out, one laid out
# other than the guide's way, a header with no table, a table with a line no
# heading claims and a name that disagrees, one with a line it cannot read,
# a header whose numbers repeat, CRLF line ends, and a marker followed by
# prose. tests/dawk/toc/data/after holds the same as they should come out.
# Both are under data/, so that the style gate reads them as inputs, not as
# code. The tool runs over a copy of before/ and the copy is compared with
# after/, byte for byte. A second run must mend nothing; each file must be
# the same to the compiler as it was, since only comments may change (dcheck
# --same-tokens); and nothing in it may have moved (dcheck --moved-lines).
#
#   usage:  cmake -DDCHECK=<the checker> -DROOT=<repository root>
#                 -DWORK=<a directory to make the copy in>
#                 [-DLAUNCHER=<a program to run it with>]
#                 -P run_toc.cmake
#           LAUNCHER is for a build made for another system: what runs its
#           programs on this one
#   exit:   0 when every check passes; otherwise an error, after every
#           failure has been printed
#
# path:      /build/cmake/config/testing/djinterp/tools/dawk/run_toc.cmake
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.15
#                                                            revised: 2026.12.15
#*******************************************************************************
cmake_minimum_required(VERSION 3.16)

if( (NOT DEFINED DCHECK)  OR
    (NOT DEFINED ROOT)    OR
    (NOT DEFINED WORK) )
    message(FATAL_ERROR
            "usage: cmake -DDCHECK=<the checker> -DROOT=<repository root> "
            "-DWORK=<a directory to make the copy in> -P run_toc.cmake")
endif()

if(NOT EXISTS "${DCHECK}")
    message(FATAL_ERROR "run_toc: no program at ${DCHECK}")
endif()

# a build for another system is run through what runs it here
set(_run "${DCHECK}")

if( (DEFINED LAUNCHER)  AND
    (NOT "${LAUNCHER}" STREQUAL "") )
    set(_run "${LAUNCHER}" "${DCHECK}")
endif()

set(_before "${ROOT}/tests/dawk/toc/data/before")
set(_after  "${ROOT}/tests/dawk/toc/data/after")
set(_tree   "${WORK}/inc")
set(_failed 0)

# the copy, from nothing: a file left by an earlier run would be compared too
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${_tree}")
file(COPY "${_before}/" DESTINATION "${_tree}")

# two runs: the first mends, the second must find nothing to mend; a finding
# left for a hand exits 1, which is no failure here, and 2 is
foreach(_pass IN ITEMS first second)
    execute_process(
        COMMAND ${_run} --toc --fix "${_tree}"
        WORKING_DIRECTORY "${ROOT}"
        OUTPUT_VARIABLE   _said_${_pass}
        ERROR_VARIABLE    _errors
        RESULT_VARIABLE   _status)

    if( (NOT _status EQUAL 0)  AND
        (NOT _status EQUAL 1) )
        message("FAIL toc: the ${_pass} run failed (${_status})\n"
                "${_said_${_pass}}${_errors}")

        math(EXPR _failed "${_failed} + 1")
    endif()
endforeach()

if(NOT _said_second MATCHES "with findings, 0 mended")
    message("FAIL toc: a second run found more to mend\n"
            "${_said_second}")

    math(EXPR _failed "${_failed} + 1")
endif()

# each file against what it should be, then against its original
file(GLOB _names RELATIVE "${_before}" "${_before}/*")

foreach(_name IN LISTS _names)
    file(READ "${_tree}/${_name}" _got HEX)
    file(READ "${_after}/${_name}" _want HEX)

    if(NOT _got STREQUAL _want)
        message("FAIL toc: ${_name} is not as it should come out")

        math(EXPR _failed "${_failed} + 1")
    endif()

    foreach(_check IN ITEMS same-tokens moved-lines)
        execute_process(
            COMMAND ${_run} "--${_check}" "${_before}/${_name}"
                    "${_tree}/${_name}"
            WORKING_DIRECTORY "${ROOT}"
            OUTPUT_VARIABLE   _printed
            ERROR_VARIABLE    _printed
            RESULT_VARIABLE   _status)

        if(NOT _status EQUAL 0)
            message("FAIL toc: ${_name} fails dcheck --${_check}\n"
                    "${_printed}")

            math(EXPR _failed "${_failed} + 1")
        endif()
    endforeach()
endforeach()

if(NOT _failed EQUAL 0)
    message(FATAL_ERROR "toc: ${_failed} check(s) did not pass")
endif()

string(REGEX MATCH "toc: [^\n]*" _summary "${_said_first}")
list(LENGTH _names _count)
message("${_summary}, of ${_count}; nothing for a second run, the tokens "
        "unchanged, nothing moved")
