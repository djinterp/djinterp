#*******************************************************************************
# djinterp [tools]                                             make_sheet.cmake
#
# Makes a review Sheet for the form's batch runs (DS34 A, DS42 B) from the
# parts beside this script, kept as text, since the tree keeps no archive:
# the parts copied under their names into a folder of their own, and zipped
# as an .xlsx file. With VERBS on, the Sheet has a Verbs tab already, with
# the answers of a verb that settles and of one that does not; with VERBS
# set to TREE, a third row too, a verb no core has that settles, for the
# runs that write a Sheet's lines into a tree (DS74 A). With NOUNS on too, a
# Nouns tab as well, with the answers of a noun that settles (DS102 A).
#
#     cmake -DOUT=<file.xlsx> [-DVERBS=ON|TREE] [-DNOUNS=ON]
#           -P make_sheet.cmake
#
# path:      /tests/djinterp/tools/djinterp/sheet/make_sheet.cmake
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
#                                                            revised: 2026.12.21
#*******************************************************************************
get_filename_component(_parts "${CMAKE_CURRENT_LIST_FILE}" DIRECTORY)
set(_folder "${OUT}.parts")
set(_suffix "")

if(VERBS)
    set(_suffix "_verbs")
endif()

if(VERBS AND NOUNS)
    set(_suffix "_nouns")
endif()

file(REMOVE_RECURSE "${_folder}")
file(MAKE_DIRECTORY "${_folder}/_rels" "${_folder}/xl/_rels"
                    "${_folder}/xl/worksheets")
configure_file("${_parts}/content_types${_suffix}.txt"
               "${_folder}/[Content_Types].xml" COPYONLY)
configure_file("${_parts}/rels.txt" "${_folder}/_rels/.rels" COPYONLY)
configure_file("${_parts}/workbook${_suffix}.txt"
               "${_folder}/xl/workbook.xml" COPYONLY)
configure_file("${_parts}/workbook_rels${_suffix}.txt"
               "${_folder}/xl/_rels/workbook.xml.rels" COPYONLY)
configure_file("${_parts}/strings.txt" "${_folder}/xl/sharedStrings.xml"
               COPYONLY)
configure_file("${_parts}/words.txt" "${_folder}/xl/worksheets/sheet1.xml"
               COPYONLY)

if(VERBS STREQUAL "TREE")
    configure_file("${_parts}/verbs_tree.txt"
                   "${_folder}/xl/worksheets/sheet2.xml" COPYONLY)
elseif(VERBS)
    configure_file("${_parts}/verbs.txt"
                   "${_folder}/xl/worksheets/sheet2.xml" COPYONLY)
endif()

if(VERBS AND NOUNS)
    configure_file("${_parts}/nouns.txt"
                   "${_folder}/xl/worksheets/sheet3.xml" COPYONLY)
endif()

file(REMOVE "${OUT}")
execute_process(COMMAND "${CMAKE_COMMAND}" -E tar cf "${OUT}" --format=zip
                        -- "[Content_Types].xml" _rels xl
                WORKING_DIRECTORY "${_folder}"
                RESULT_VARIABLE   _status)

if(NOT _status EQUAL 0)
    message(FATAL_ERROR "make_sheet: ${OUT} could not be made: ${_status}")
endif()
