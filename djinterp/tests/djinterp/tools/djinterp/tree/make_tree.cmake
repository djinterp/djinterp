#*******************************************************************************
# djinterp [tools]                                              make_tree.cmake
#
# Makes a tree for the word form's runs that add words to one (DS51 B): the
# lexicons beside this script, kept as text, copied to
# res/desc/en/core.lex and res/desc/en/container.stack.lex in a folder of
# their own, made anew.
#
#     cmake -DOUT=<folder> -P make_tree.cmake
#
# path:      /tests/djinterp/tools/djinterp/tree/make_tree.cmake
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.11
#                                                            revised: 2026.12.11
#*******************************************************************************
get_filename_component(_lexicons "${CMAKE_CURRENT_LIST_FILE}" DIRECTORY)
set(_language "${OUT}/res/desc/en")

file(REMOVE_RECURSE "${OUT}")
file(MAKE_DIRECTORY "${_language}")
configure_file("${_lexicons}/core.txt" "${_language}/core.lex" COPYONLY)
configure_file("${_lexicons}/container.stack.txt"
               "${_language}/container.stack.lex" COPYONLY)
