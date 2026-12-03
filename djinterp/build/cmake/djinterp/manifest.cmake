# =============================================================================
# djinterp - build/cmake/djinterp/manifest.cmake
#
#   The nested modules (rulings 51 and 52 of 2026.11.18; where a module's
# manifest lives, 85, built as recommended on 2026.11.30). A folder below
# one of the modules is part of that module until it declares itself one,
# to depth 4: net is 1, net.http 2, net.http.http3 3, and one more below.
# It declares itself in a manifest: one CMake file a module, under
# build/cmake/djinterp/modules/ at the module's place among the modules,
# holding one call:
#
#     # build/cmake/djinterp/modules/net/http/http3.cmake
#     djinterp_module(net.http.http3
#         PARENT    net.http
#         TIER      preview
#         REQUIRES  openssl
#         LIBRARY   djinterp_c_net_http3
#         API       NET_HTTP3)
#
#   A module's name is its place, its parts joined by dots; its manifest's
# path is the same parts joined by slashes. The first part is a module,
# a folder under modules/ (db, net, parse, ...), which needs no manifest.
# Each part is lower case: a letter, then letters, digits or _.
#
#   Its folders follow from its name: modules/<its first part>/<language>/
# <its other parts as a path>, for c and cpp, under inc/djinterp,
# src/djinterp, tests/djinterp, the testing tree
# (build/cmake/config/testing/djinterp) and docs/djinterp.
# net.http.http3's are modules/net/c/http/http3 and
# modules/net/cpp/http/http3. A folder is in the deepest module whose
# folder holds it; at least one of a module's folders must exist.
#
#   The call's fields (51: the module, its parent, its dependencies, its
# tier and the names it takes; 52: what it has of its own):
#     PARENT     the module it nests in: its name without the last part.
#                A parent that is not a top-level module is declared too.
#     TIER       stable or preview, as the roadmap's tiers.
#     DEPENDS    djinterp modules it uses besides its parent: top-level
#                ones or declared ones.
#     REQUIRES   outside libraries, by the name the build gives them
#                (djinterp::<name>: openssl, curl, libssh2, ...).
#     LIBRARY    a library of its own, with API, its export macro's name
#                (D_<API>_API). Only a module that REQUIRES something has
#                one (52: a dependency its parent doesn't need); every
#                other nested module builds into its parent's library.
#     KNOBS      its knobs' prefix; D_CFG_<NAME>_ if left out
#                (net.http.http3: D_CFG_NET_HTTP_HTTP3_).
#     CONFIG     its config header, from the project root, if it has one.
#     NAMESPACE  its C++ namespace; djinterp::<parts> if left out.
#     DOC        its page, from the project root, if it has one.
#
#   What reads it:
#     the test labels  a suite in a declared module's folder takes every
#                      label of its chain, outermost first (net,
#                      net.http, net.http.http3), so ctest -L '^net$'
#                      still runs all of net; each module has its target,
#                      djinterp_tests_<name with _ for .>.
#     the libraries    a module with LIBRARY is built from the .c and
#                      .cpp files under its src/ folders (less a deeper
#                      module's own library's), linking its nearest
#                      ancestor's library and what it REQUIRES; where one
#                      of those was not found, it is skipped, with a
#                      status line. A source belongs to one library
#                      (library.cmake stops the configure otherwise).
#     the banner tags  check_style.py and banner_tags.py read the
#                      manifests' paths: a file in a declared module's
#                      folder is tagged with its name, [c][net.http.http3].
#     the gate         scripts/ci/check_modules.py holds every manifest to
#                      these rules on each push, before a configure does.
#
#   No module is declared until a lane declares one; until then every
# folder is part of its top-level module, as before.
# =============================================================================

set(DJINTERP_MODULES_ROOT "${CMAKE_CURRENT_LIST_DIR}/modules")
set(_DJINTERP_MODULE_FIELDS
    PARENT TIER DEPENDS REQUIRES LIBRARY API KNOBS CONFIG NAMESPACE DOC)


# djinterp_module_is_top(<out> <name>)
#   TRUE where <name> is a module, a folder under modules/.
function(djinterp_module_is_top _out _name)
    set(_is FALSE)
    if (IS_DIRECTORY "${DJINTERP_INC_ROOT}/djinterp/modules/${_name}")
        set(_is TRUE)
    endif()
    set(${_out} ${_is} PARENT_SCOPE)
endfunction()


# djinterp_module_folders(<out> <name>)
#   The folders of a module, relative to a root's djinterp/, that exist
# under one of the roots: modules/<first part>/<language>/<other parts as a
# path>.
function(djinterp_module_folders _out _name)
    string(REPLACE "." ";" _parts "${_name}")
    list(GET _parts 0 _top)
    list(REMOVE_AT _parts 0)
    string(REPLACE ";" "/" _path "${_parts}")
    set(_folders "")
    foreach(_language c cpp)
        set(_folder "modules/${_top}/${_language}")
        if (_path)
            set(_folder "${_folder}/${_path}")
        endif()
        foreach(_root "${DJINTERP_INC_ROOT}/djinterp"
                      "${DJINTERP_SRC_ROOT}/djinterp"
                      "${DJINTERP_TESTS_ROOT}/djinterp"
                      "${DJINTERP_CONFIG_ROOT}/testing/djinterp"
                      "${DJINTERP_PROJECT_ROOT}/docs/djinterp")
            if (IS_DIRECTORY "${_root}/${_folder}")
                list(APPEND _folders "${_folder}")
                break()
            endif()
        endforeach()
    endforeach()
    set(${_out} "${_folders}" PARENT_SCOPE)
endfunction()


# djinterp_module(<name> PARENT <name> TIER <tier> ...)
#   A manifest's one call: checks it, and records the module. The fields
# are described at the top of this file.
function(djinterp_module _name)
    cmake_parse_arguments(_m ""
        "PARENT;TIER;LIBRARY;API;KNOBS;CONFIG;NAMESPACE;DOC"
        "DEPENDS;REQUIRES" ${ARGN})

    set(_where "${CMAKE_CURRENT_LIST_FILE}")
    file(RELATIVE_PATH _rel "${DJINTERP_MODULES_ROOT}" "${_where}")
    string(REGEX REPLACE "\\.cmake$" "" _stem "${_rel}")
    string(REPLACE "/" "." _expected "${_stem}")
    set(_say "djinterp: the manifest ${_rel}")

    if (_m_UNPARSED_ARGUMENTS)
        message(FATAL_ERROR "${_say}: fields it does not know: "
                            "${_m_UNPARSED_ARGUMENTS}")
    endif()
    if (NOT _name STREQUAL _expected)
        message(FATAL_ERROR "${_say} declares ${_name}; its path names "
                            "${_expected}")
    endif()
    if (NOT _name MATCHES "^[a-z][a-z0-9_]*(\\.[a-z][a-z0-9_]*)+$")
        message(FATAL_ERROR "${_say}: ${_name} is not a nested module's "
                            "name (lower-case parts joined by dots)")
    endif()

    string(REPLACE "." ";" _parts "${_name}")
    list(LENGTH _parts _depth)
    if (_depth GREATER 4)
        message(FATAL_ERROR "${_say}: ${_name} is ${_depth} deep; a module "
                            "nests to depth 4 (ruling 51)")
    endif()
    list(GET _parts 0 _top)
    djinterp_module_is_top(_is_top "${_top}")
    if (NOT _is_top)
        message(FATAL_ERROR "${_say}: ${_top} is not a module, a folder "
                            "under modules/")
    endif()

    list(REMOVE_AT _parts -1)
    list(JOIN _parts "." _parent)
    if (NOT _m_PARENT STREQUAL _parent)
        message(FATAL_ERROR "${_say}: its PARENT is '${_m_PARENT}'; "
                            "${_name}'s parent is ${_parent}")
    endif()
    if (NOT _m_TIER MATCHES "^(stable|preview)$")
        message(FATAL_ERROR "${_say}: its TIER is '${_m_TIER}', not "
                            "stable or preview")
    endif()

    if (_m_LIBRARY AND NOT _m_API)
        message(FATAL_ERROR "${_say}: a LIBRARY needs its API name")
    endif()
    if (_m_API AND NOT _m_LIBRARY)
        message(FATAL_ERROR "${_say}: an API name without a LIBRARY")
    endif()
    if (_m_LIBRARY AND NOT _m_REQUIRES)
        message(FATAL_ERROR "${_say}: a library of its own is for a "
                            "module that REQUIRES what its parent doesn't "
                            "(ruling 52); without REQUIRES it builds into "
                            "its parent's")
    endif()
    if (_m_LIBRARY AND NOT _m_LIBRARY MATCHES "^djinterp_")
        message(FATAL_ERROR "${_say}: its LIBRARY ${_m_LIBRARY} does not "
                            "begin djinterp_")
    endif()
    if (_m_API AND NOT _m_API MATCHES "^[A-Z][A-Z0-9_]*$")
        message(FATAL_ERROR "${_say}: its API ${_m_API} is not an upper-case "
                            "name")
    endif()

    djinterp_module_folders(_folders "${_name}")
    if (NOT _folders)
        string(REPLACE "." ";" _parts "${_name}")
        list(GET _parts 0 _top)
        list(REMOVE_AT _parts 0)
        string(REPLACE ";" "/" _path "${_parts}")
        message(FATAL_ERROR "${_say}: ${_name} has no folder: none of "
                            "modules/${_top}/c/${_path} or "
                            "modules/${_top}/cpp/${_path} is under inc/, "
                            "src/, tests/ or the testing tree")
    endif()

    foreach(_file IN ITEMS ${_m_CONFIG} ${_m_DOC})
        if (NOT EXISTS "${DJINTERP_PROJECT_ROOT}/${_file}")
            message(FATAL_ERROR "${_say}: ${_file} is not in the tree")
        endif()
    endforeach()

    string(TOUPPER "${_name}" _upper)
    string(REPLACE "." "_" _upper "${_upper}")
    if (NOT _m_KNOBS)
        set(_m_KNOBS "D_CFG_${_upper}_")
    elseif (NOT _m_KNOBS MATCHES "^D_CFG_[A-Z0-9_]*_$")
        message(FATAL_ERROR "${_say}: its KNOBS ${_m_KNOBS} is not a "
                            "prefix D_CFG_..._")
    endif()
    if (NOT _m_NAMESPACE)
        string(REPLACE "." "::" _namespace "${_name}")
        set(_m_NAMESPACE "djinterp::${_namespace}")
    elseif (NOT _m_NAMESPACE MATCHES "^djinterp(::[a-z][a-z0-9_]*)+$")
        message(FATAL_ERROR "${_say}: its NAMESPACE ${_m_NAMESPACE} is not "
                            "in djinterp::")
    endif()

    get_property(_known GLOBAL PROPERTY DJINTERP_MODULES)
    if (_name IN_LIST _known)
        message(FATAL_ERROR "${_say}: ${_name} is declared twice")
    endif()
    set_property(GLOBAL APPEND PROPERTY DJINTERP_MODULES "${_name}")
    set_property(GLOBAL PROPERTY "DJINTERP_MODULE_${_name}_FOLDERS"
                 "${_folders}")
    set_property(GLOBAL PROPERTY "DJINTERP_MODULE_${_name}_MANIFEST"
                 "${_rel}")
    foreach(_field IN LISTS _DJINTERP_MODULE_FIELDS)
        set_property(GLOBAL PROPERTY "DJINTERP_MODULE_${_name}_${_field}"
                     "${_m_${_field}}")
    endforeach()
endfunction()


# djinterp_module_chain(<out> <directory>)
#   The modules a directory of the testing tree belongs to, outermost
# first: its top-level module (djinterp_test_module's), then each declared
# module whose folder holds it, as far down as they are declared
# (net;net.http;net.http.http3). Empty where djinterp_test_module is.
function(djinterp_module_chain _out _dir)
    djinterp_test_module(_top "${_dir}")
    set(_chain "${_top}")
    get_property(_known GLOBAL PROPERTY DJINTERP_MODULES)
    file(RELATIVE_PATH _leaf "${DJINTERP_CONFIG_ROOT}/testing/djinterp"
         "${_dir}")
    if (_top AND _known AND _leaf MATCHES "^modules/[^/]+/(c|cpp)/")
        string(REPLACE "/" ";" _parts "${_leaf}")
        list(REMOVE_AT _parts 0 1 2)
        list(LENGTH _parts _count)
        set(_name "${_top}")
        if (_count GREATER 0)
            math(EXPR _last "${_count} - 1")
            foreach(_i RANGE 0 ${_last})
                list(GET _parts ${_i} _part)
                if (NOT "${_name}.${_part}" IN_LIST _known)
                    break()
                endif()
                set(_name "${_name}.${_part}")
                list(APPEND _chain "${_name}")
            endforeach()
        endif()
    endif()
    set(${_out} "${_chain}" PARENT_SCOPE)
endfunction()


# _djinterp_module_library(<name>)
#   A declared module's own library, from the sources under its src/
# folders that no deeper module's own library takes.
function(_djinterp_module_library _name)
    get_property(_library GLOBAL PROPERTY "DJINTERP_MODULE_${_name}_LIBRARY")
    get_property(_api GLOBAL PROPERTY "DJINTERP_MODULE_${_name}_API")
    get_property(_requires GLOBAL PROPERTY
                 "DJINTERP_MODULE_${_name}_REQUIRES")
    get_property(_folders GLOBAL PROPERTY "DJINTERP_MODULE_${_name}_FOLDERS")
    get_property(_known GLOBAL PROPERTY DJINTERP_MODULES)

    set(_missing "")
    set(_links "")
    foreach(_outside IN LISTS _requires)
        if (TARGET djinterp::${_outside})
            list(APPEND _links djinterp::${_outside})
        else()
            list(APPEND _missing ${_outside})
        endif()
    endforeach()
    if (_missing)
        list(JOIN _missing ", " _missing)
        message(STATUS "djinterp: ${_name}: ${_library} skipped: it needs "
                       "${_missing}")
        return()
    endif()

    # the deeper modules' own libraries keep their folders
    set(_others "")
    foreach(_other IN LISTS _known)
        get_property(_other_library GLOBAL PROPERTY
                     "DJINTERP_MODULE_${_other}_LIBRARY")
        string(FIND "${_other}" "${_name}." _at)
        if (_other_library AND _at EQUAL 0)
            get_property(_other_folders GLOBAL PROPERTY
                         "DJINTERP_MODULE_${_other}_FOLDERS")
            list(APPEND _others ${_other_folders})
        endif()
    endforeach()

    set(_sources "")
    foreach(_folder IN LISTS _folders)
        file(GLOB_RECURSE _found CONFIGURE_DEPENDS
             "${DJINTERP_SRC_ROOT}/djinterp/${_folder}/*.c"
             "${DJINTERP_SRC_ROOT}/djinterp/${_folder}/*.cpp")
        foreach(_source IN LISTS _found)
            set(_theirs FALSE)
            foreach(_other IN LISTS _others)
                string(FIND "${_source}"
                       "${DJINTERP_SRC_ROOT}/djinterp/${_other}/" _at)
                if (_at EQUAL 0)
                    set(_theirs TRUE)
                endif()
            endforeach()
            if (NOT _theirs)
                list(APPEND _sources "${_source}")
            endif()
        endforeach()
    endforeach()
    if (NOT _sources)
        message(STATUS "djinterp: ${_name}: ${_library} has no sources yet")
        return()
    endif()

    # its nearest ancestor's library, or its top-level module's, or the
    # runtime
    string(REPLACE "." ";" _parts "${_name}")
    list(GET _parts 0 _top)
    set(_parent_library "")
    set(_ancestor "${_name}")
    while (_ancestor MATCHES "\\.")
        string(REGEX REPLACE "\\.[^.]*$" "" _ancestor "${_ancestor}")
        get_property(_target GLOBAL PROPERTY
                     "DJINTERP_MODULE_${_ancestor}_LIBRARY")
        if (_target AND TARGET ${_target})
            set(_parent_library ${_target})
            break()
        endif()
    endwhile()
    if (NOT _parent_library)
        if (TARGET djinterp_c_${_top})
            set(_parent_library djinterp_c_${_top})
        else()
            set(_parent_library djinterp_c_runtime)
        endif()
    endif()

    djinterp_add_library(${_library}
        API     ${_api}
        SOURCES ${_sources}
        LINKS   ${_parent_library} ${_links})
    message(STATUS "djinterp: ${_name}: ${_library}, linking "
                   "${_parent_library}")
endfunction()


# djinterp_load_modules()
#   Reads every manifest under build/cmake/djinterp/modules/, checks what
# one manifest alone can't (a parent and each dependency declared), and
# makes the declared modules' own libraries. Called once, after the
# top-level modules' libraries and before the testing tree.
function(djinterp_load_modules)
    set_property(GLOBAL PROPERTY DJINTERP_MODULES "")
    if (NOT IS_DIRECTORY "${DJINTERP_MODULES_ROOT}")
        message(STATUS "djinterp: no nested module is declared")
        return()
    endif()

    file(GLOB_RECURSE _manifests CONFIGURE_DEPENDS LIST_DIRECTORIES false
         "${DJINTERP_MODULES_ROOT}/*")
    list(SORT _manifests)
    foreach(_manifest IN LISTS _manifests)
        file(RELATIVE_PATH _rel "${DJINTERP_MODULES_ROOT}" "${_manifest}")
        if (NOT _rel MATCHES "\\.cmake$")
            message(FATAL_ERROR "djinterp: modules/${_rel} is not a "
                                "manifest; the folder holds manifests alone")
        endif()
        get_property(_before GLOBAL PROPERTY DJINTERP_MODULES)
        list(LENGTH _before _before)
        include("${_manifest}")
        get_property(_after GLOBAL PROPERTY DJINTERP_MODULES)
        list(LENGTH _after _after)
        math(EXPR _added "${_after} - ${_before}")
        if (NOT _added EQUAL 1)
            message(FATAL_ERROR "djinterp: the manifest ${_rel} declares "
                                "${_added} modules, not one")
        endif()
    endforeach()

    get_property(_known GLOBAL PROPERTY DJINTERP_MODULES)
    foreach(_name IN LISTS _known)
        get_property(_rel GLOBAL PROPERTY "DJINTERP_MODULE_${_name}_MANIFEST")
        get_property(_parent GLOBAL PROPERTY "DJINTERP_MODULE_${_name}_PARENT")
        get_property(_depends GLOBAL PROPERTY
                     "DJINTERP_MODULE_${_name}_DEPENDS")
        if (_parent MATCHES "\\." AND NOT _parent IN_LIST _known)
            message(FATAL_ERROR "djinterp: the manifest ${_rel}: its parent "
                                "${_parent} is not declared")
        endif()
        foreach(_module IN LISTS _depends)
            # a module under modules/, a core one, or a declared one
            djinterp_module_is_top(_is_top "${_module}")
            set(_core "${DJINTERP_INC_ROOT}/djinterp")
            if (NOT _is_top AND
                NOT IS_DIRECTORY "${_core}/c/${_module}" AND
                NOT IS_DIRECTORY "${_core}/cpp/${_module}" AND
                NOT _module IN_LIST _known)
                message(FATAL_ERROR "djinterp: the manifest ${_rel}: it "
                                    "DEPENDS on ${_module}, which is neither "
                                    "a module nor declared")
            endif()
        endforeach()
    endforeach()

    # outermost first, so an ancestor's library exists before its own
    foreach(_name IN LISTS _known)
        get_property(_library GLOBAL PROPERTY
                     "DJINTERP_MODULE_${_name}_LIBRARY")
        if (_library)
            _djinterp_module_library(${_name})
        endif()
    endforeach()

    list(LENGTH _known _count)
    message(STATUS "djinterp: ${_count} nested modules declared")
endfunction()
