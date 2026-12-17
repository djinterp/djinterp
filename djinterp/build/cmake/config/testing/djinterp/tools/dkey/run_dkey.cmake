# =============================================================================
# djinterp [test] -
# build/cmake/config/testing/djinterp/tools/dkey/run_dkey.cmake
#
#   dkey_tests: runs dkey as a user would, in a fresh directory, and
# checks each exit status and file. Every check prints "ok " or "FAIL "; a
# FAIL fails the test.
#   Passphrases come from files, so that nothing is asked on a terminal;
# scrypt runs at N = 2^14, so that the test is quick. Where OPENSSL names
# an openssl of version 3 or later, a key outside dkey signs too: openssl
# makes it, dkey imports its public half, prepares, and attaches openssl's
# signature.
#
#     cmake -DDKEY=<dkey> -DWORK=<directory> [-DLAUNCHER=<emulator>]
#           [-DOPENSSL=<openssl>] -P run_dkey.cmake
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.04
# =============================================================================

cmake_minimum_required(VERSION 3.19)

if ( (NOT DKEY) OR
     (NOT WORK) )
    message(FATAL_ERROR "FAIL usage: -DDKEY=<dkey> -DWORK=<directory>")
endif()

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

set(_failures 0)

# runs dkey with the arguments given; its status in _status, its output
# (both streams) in _output. A sanitizer's report, in a build with
# sanitizers, is a failure whatever the status.
macro(_dkey)
    execute_process(COMMAND ${LAUNCHER} "${DKEY}" ${ARGN}
                    WORKING_DIRECTORY "${WORK}"
                    RESULT_VARIABLE   _status
                    OUTPUT_VARIABLE   _output
                    ERROR_VARIABLE    _output)

    if (_output MATCHES "Sanitizer|runtime error:")
        message(STATUS "FAIL sanitizer report: dkey ${ARGN}\n${_output}")
        math(EXPR _failures "${_failures} + 1")
    endif()
endmacro()

# a check: its name, whether it held
function(_check _name)
    if (${ARGN})
        message(STATUS "ok   ${_name}")
    else()
        message(STATUS "FAIL ${_name}")
        math(EXPR _n "${_failures} + 1")
        set(_failures ${_n} PARENT_SCOPE)
    endif()
endfunction()

# hexadecimal digits with the first one changed
function(_flip _out _hex)
    string(SUBSTRING "${_hex}" 0 1 _first)
    string(SUBSTRING "${_hex}" 1 -1 _rest)

    if (_first STREQUAL "0")
        set(_first "1")
    else()
        set(_first "0")
    endif()

    set(${_out} "${_first}${_rest}" PARENT_SCOPE)
endfunction()

# a file private to its owner
function(_private _file _text)
    file(WRITE "${WORK}/${_file}" "${_text}")
    if (NOT CMAKE_HOST_WIN32)
        file(CHMOD "${WORK}/${_file}" PERMISSIONS OWNER_READ OWNER_WRITE)
    endif()
endfunction()

# a file whose lines end CR LF on every platform: file(WRITE) leaves line
# ends to the platform's C runtime, which on Windows writes each "\n" as
# "\r\n" and so would make a CR LF a CR CR LF; configure_file sets them
# itself. _text's lines end "\n"; nothing is substituted, as it holds no
# @name@ and @ONLY leaves ${...} alone.
function(_crlf _file _text)
    file(WRITE "${WORK}/${_file}.lf" "${_text}")
    configure_file("${WORK}/${_file}.lf" "${WORK}/${_file}"
                   @ONLY NEWLINE_STYLE CRLF)
    file(REMOVE "${WORK}/${_file}.lf")
endfunction()

# the module: any bytes will do, since dkey signs what it is given
file(WRITE "${WORK}/example.so" "these bytes stand for a module\n")

_private(pass.txt  "correct horse battery staple\n")
_crlf(pass2.txt "another long passphrase\n")
if (NOT CMAKE_HOST_WIN32)
    file(CHMOD "${WORK}/pass2.txt" PERMISSIONS OWNER_READ OWNER_WRITE)
endif()
_private(wrong.txt "not the passphrase\n")
_private(short.txt "short\n")

set(_new --passphrase-file pass.txt --kdf-log2 14)
set(_pass --passphrase-file pass.txt)

# keys, encrypted
_dkey(gen secret.key public.key ${_new})
file(READ "${WORK}/secret.key" _secret)
_check("gen" _status EQUAL 0 AND EXISTS "${WORK}/public.key" AND
       _secret MATCHES "^djinterp-ed25519-secret-key 2\nscrypt: 14 8 1\n")
file(READ "${WORK}/public.key" _public)
_dkey(gen secret.key public.key ${_new})
file(READ "${WORK}/secret.key" _secret_after)
file(READ "${WORK}/public.key" _public_after)
_check("gen_no_overwrite" _status EQUAL 1 AND
       _secret STREQUAL _secret_after AND _public STREQUAL _public_after)
_dkey(gen short.key short.pub --passphrase-file short.txt --kdf-log2 14)
_check("gen_short_passphrase" _status EQUAL 1 AND
       NOT EXISTS "${WORK}/short.key" AND NOT EXISTS "${WORK}/short.pub")
_dkey(gen range.key range.pub --passphrase-file pass.txt --kdf-log2 13)
set(_low ${_status})
_dkey(gen range.key range.pub --passphrase-file pass.txt --kdf-log2 21)
_check("gen_kdf_range" _low EQUAL 2 AND _status EQUAL 2 AND
       NOT EXISTS "${WORK}/range.key")

string(REGEX MATCH "[0-9a-f]+\n$" _public_hex "${_public}")
string(STRIP "${_public_hex}" _public_hex)
string(LENGTH "${_public_hex}" _public_hex_length)
_dkey(public secret.key ${_pass})
string(FIND "${_output}" "key: ${_public_hex}" _at)
_check("public" _status EQUAL 0 AND _public_hex_length EQUAL 64 AND
       _at GREATER -1)
_dkey(public public.key)
string(FIND "${_output}" "key: ${_public_hex}" _at)
_check("public_of_public" _status EQUAL 0 AND _at GREATER -1)
_dkey(public secret.key --passphrase-file wrong.txt)
_check("public_wrong_passphrase" _status EQUAL 1)

# a key in the clear
_dkey(gen clear.key clear.pub --no-passphrase)
file(READ "${WORK}/clear.key" _clear)
_check("gen_clear" _status EQUAL 0 AND
       _clear MATCHES "^djinterp-ed25519-secret-key 1\n[0-9a-f]+\n$")
_dkey(gen clear2.key clear2.pub --no-passphrase --kdf-log2 14)
_check("gen_clear_kdf" _status EQUAL 2)

_dkey(gen other.key other_public.key ${_new})

# signing and verifying
_dkey(sign secret.key example.so --name example --version 1.2.3 ${_pass})
_check("sign" _status EQUAL 0 AND EXISTS "${WORK}/example.so.djsig")
file(READ "${WORK}/example.so.djsig" _signature)
_dkey(sign secret.key example.so --name example --version 1.2.4
      --passphrase-file wrong.txt)
file(READ "${WORK}/example.so.djsig" _signature_after)
_check("sign_wrong_passphrase" _status EQUAL 1 AND
       _signature STREQUAL _signature_after)

# fields a signature cannot have, and an empty module, refused before a
# passphrase is read (here, from a file that is not there)
_dkey(sign secret.key example.so --name example --version 1
      --passphrase-file missing.txt)
set(_version_status ${_status})
_dkey(sign secret.key example.so --name Example --version 1.2.3
      --passphrase-file missing.txt)
set(_name_status ${_status})
_dkey(prepare public.key example.so --name example --version 1.2.3
      --platform Linux)
_check("fields_refused" _version_status EQUAL 2 AND _name_status EQUAL 2 AND
       _status EQUAL 2)
file(WRITE "${WORK}/empty.so" "")
_dkey(sign secret.key empty.so --name example --version 1.2.3
      --passphrase-file missing.txt)
string(FIND "${_output}" "is empty" _at)
_check("empty_module" _status EQUAL 1 AND _at GREATER -1 AND
       NOT EXISTS "${WORK}/empty.so.djsig")

_dkey(verify public.key example.so)
_check("verify" _status EQUAL 0)
_dkey(verify public.key example.so --name example)
_check("verify_name" _status EQUAL 0)
_dkey(verify public.key example.so --name other)
_check("verify_other_name" _status EQUAL 1)
_dkey(verify public.key example.so --platform plan9-sparc)
_check("verify_other_platform" _status EQUAL 1)
_dkey(verify other_public.key example.so)
_check("verify_other_key" _status EQUAL 1)

# a changed module
file(READ "${WORK}/example.so" _module)
file(APPEND "${WORK}/example.so" "x")
_dkey(verify public.key example.so)
_check("module_grown" _status EQUAL 1)
string(REPLACE "bytes" "bytez" _changed "${_module}")
file(WRITE "${WORK}/example.so" "${_changed}")
_dkey(verify public.key example.so)
_check("module_changed" _status EQUAL 1)
file(WRITE "${WORK}/example.so" "${_module}")
_dkey(verify public.key example.so)
_check("module_restored" _status EQUAL 0)

# a changed signature
string(REPLACE "version: 1.2.3" "version: 1.2.4" _changed "${_signature}")
file(WRITE "${WORK}/example.so.djsig" "${_changed}")
_dkey(verify public.key example.so)
_check("signature_changed" _status EQUAL 1)
_crlf(example.so.djsig "${_signature}")
_dkey(verify public.key example.so)
_check("signature_respelled" _status EQUAL 1)
file(WRITE "${WORK}/example.so.djsig" "${_signature}")

# another output, and the backends
_dkey(sign secret.key example.so --name example --version 1.2.3
      --output elsewhere.djsig --backend auto ${_pass})
file(READ "${WORK}/elsewhere.djsig" _elsewhere)
_check("output_auto" _status EQUAL 0 AND _elsewhere STREQUAL _signature)

# an encrypted key file changed: its key, or its cost
string(REGEX MATCH "secret: ([0-9a-f]+)" _ "${_secret}")
set(_secret_hex "${CMAKE_MATCH_1}")
_flip(_flipped "${_secret_hex}")
string(REPLACE "secret: ${_secret_hex}" "secret: ${_flipped}" _changed
       "${_secret}")
_private(changed.key "${_changed}")
_dkey(public changed.key ${_pass})
set(_key_changed ${_status})
string(REPLACE "scrypt: 14 8 1" "scrypt: 15 8 1" _changed "${_secret}")
_private(changed.key "${_changed}")
_dkey(public changed.key ${_pass})
_check("key_file_changed" _key_changed EQUAL 1 AND _status EQUAL 1)

# passwd: a new passphrase, none, and one again
file(COPY "${WORK}/secret.key" DESTINATION "${WORK}/copy")
_dkey(passwd copy/secret.key ${_pass} --new-passphrase-file pass2.txt
      --kdf-log2 14)
set(_changed_status ${_status})
_dkey(public copy/secret.key ${_pass})
set(_old_status ${_status})
_dkey(public copy/secret.key --passphrase-file pass2.txt)
string(FIND "${_output}" "${_public_hex}" _at)
_check("passwd" _changed_status EQUAL 0 AND _old_status EQUAL 1 AND
       _status EQUAL 0 AND _at GREATER -1)
_dkey(passwd copy/secret.key --passphrase-file pass2.txt --no-passphrase)
file(READ "${WORK}/copy/secret.key" _copy)
_check("passwd_clear" _status EQUAL 0 AND
       _copy MATCHES "^djinterp-ed25519-secret-key 1\n")
_dkey(passwd copy/secret.key --new-passphrase-file pass.txt --kdf-log2 14)
file(READ "${WORK}/copy/secret.key" _copy)
_dkey(sign copy/secret.key example.so --name example --version 1.2.3
      --output copy.djsig ${_pass})
file(READ "${WORK}/copy.djsig" _copy_signature)
_check("passwd_encrypted" _status EQUAL 0 AND
       _copy MATCHES "^djinterp-ed25519-secret-key 2\n" AND
       _copy_signature STREQUAL _signature)
_dkey(passwd copy/secret.key ${_pass} --no-passphrase
      --new-passphrase-file pass2.txt)
_check("passwd_usage" _status EQUAL 2)

# signing elsewhere: prepare, sign the bytes as they are, attach; here the
# signature is the one sign made, since Ed25519's are deterministic
_dkey(prepare public.key example.so --name example --version 1.2.3)
file(READ "${WORK}/example.so.tosign" _tosign)
string(LENGTH "${_tosign}" _tosign_length)
string(SUBSTRING "${_signature}" 0 ${_tosign_length} _signed_part)
_check("prepare" _status EQUAL 0 AND _tosign STREQUAL _signed_part)
string(REGEX MATCH "signature: ([0-9a-f]+)" _ "${_signature}")
set(_made "${CMAKE_MATCH_1}")
file(WRITE "${WORK}/made.hex" "${_made}\n")
_dkey(attach public.key example.so made.hex --output attached.djsig
      --name example --version 1.2.3)
file(READ "${WORK}/attached.djsig" _attached)
_check("attach" _status EQUAL 0 AND _attached STREQUAL _signature)
string(TOUPPER "${_made}" _upper)
_crlf(made_upper.hex "${_upper}\n")
_dkey(attach public.key example.so made_upper.hex --output upper.djsig)
file(READ "${WORK}/upper.djsig" _upper_signature)
_check("attach_uppercase_crlf" _status EQUAL 0 AND
       _upper_signature STREQUAL _signature)

string(SUBSTRING "${_made}" 0 127 _short)
file(WRITE "${WORK}/bad.hex" "${_short}\n")
_dkey(attach public.key example.so bad.hex --output bad.djsig)
set(_short_status ${_status})
_flip(_flipped "${_made}")
file(WRITE "${WORK}/bad.hex" "${_flipped}\n")
_dkey(attach public.key example.so bad.hex --output bad.djsig)
_check("attach_bad_signature" _short_status EQUAL 1 AND _status EQUAL 1 AND
       NOT EXISTS "${WORK}/bad.djsig")
_dkey(attach other_public.key example.so made.hex --output bad.djsig)
_check("attach_other_key" _status EQUAL 1 AND NOT EXISTS "${WORK}/bad.djsig")
_dkey(attach public.key example.so made.hex --output bad.djsig
      --version 1.2.4)
_check("attach_other_version" _status EQUAL 1 AND
       NOT EXISTS "${WORK}/bad.djsig")
string(REPLACE "version: 1.2.3" "version: 1.2.9" _edited "${_tosign}")
file(WRITE "${WORK}/edited.tosign" "${_edited}")
_dkey(attach public.key example.so made.hex --input edited.tosign
      --output bad.djsig)
_check("attach_edited_bytes" _status EQUAL 1 AND
       NOT EXISTS "${WORK}/bad.djsig")
file(APPEND "${WORK}/example.so" "x")
_dkey(attach public.key example.so made.hex --output bad.djsig)
file(WRITE "${WORK}/example.so" "${_module}")
_check("attach_changed_module" _status EQUAL 1 AND
       NOT EXISTS "${WORK}/bad.djsig")

# import: a public key in hexadecimal
file(WRITE "${WORK}/device.hex" "${_public_hex}\n")
_dkey(import device.hex imported.pub)
file(READ "${WORK}/imported.pub" _imported)
_check("import_hex" _status EQUAL 0 AND _imported STREQUAL _public)
_dkey(import device.hex imported.pub)
_check("import_no_overwrite" _status EQUAL 1)
file(WRITE "${WORK}/zero.hex"
     "0000000000000000000000000000000000000000000000000000000000000000\n")
_dkey(import zero.hex zero.pub)
_check("import_small_order" _status EQUAL 1 AND NOT EXISTS "${WORK}/zero.pub")

# a key outside dkey, where openssl 3 is there to hold it
set(_openssl_ok FALSE)
if (OPENSSL)
    execute_process(COMMAND "${OPENSSL}" version
                    OUTPUT_VARIABLE _openssl_version
                    RESULT_VARIABLE _openssl_status)
    if ( (_openssl_status EQUAL 0) AND
         (_openssl_version MATCHES "^OpenSSL [3-9]") )
        set(_openssl_ok TRUE)
    endif()
endif()

if (_openssl_ok)
    execute_process(COMMAND "${OPENSSL}" genpkey -algorithm ed25519
                            -out device.pem
                    WORKING_DIRECTORY "${WORK}" RESULT_VARIABLE _s1
                    OUTPUT_QUIET ERROR_QUIET)
    execute_process(COMMAND "${OPENSSL}" pkey -in device.pem -pubout
                            -outform DER -out device.der
                    WORKING_DIRECTORY "${WORK}" RESULT_VARIABLE _s2
                    OUTPUT_QUIET ERROR_QUIET)
    _dkey(import device.der device.pub)
    set(_import_status ${_status})
    _dkey(prepare device.pub example.so --name example --version 2.0.0)
    set(_prepare_status ${_status})
    execute_process(COMMAND "${OPENSSL}" pkeyutl -sign -inkey device.pem
                            -rawin -in example.so.tosign
                            -out example.so.sig
                    WORKING_DIRECTORY "${WORK}" RESULT_VARIABLE _s3
                    OUTPUT_QUIET ERROR_QUIET)
    _dkey(attach device.pub example.so example.so.sig)
    set(_attach_status ${_status})
    _dkey(verify device.pub example.so --name example)
    _check("openssl_signs" _s1 EQUAL 0 AND _s2 EQUAL 0 AND _s3 EQUAL 0 AND
           _import_status EQUAL 0 AND _prepare_status EQUAL 0 AND
           _attach_status EQUAL 0 AND _status EQUAL 0)
    _dkey(verify public.key example.so)
    _check("openssl_not_ours" _status EQUAL 1)
else()
    message(STATUS "skip openssl_signs: no openssl 3 named by OPENSSL")
endif()

# secret key and passphrase files others can read
if (NOT CMAKE_HOST_WIN32)
    file(CHMOD "${WORK}/secret.key" PERMISSIONS OWNER_READ OWNER_WRITE
         GROUP_READ WORLD_READ)
    _dkey(sign secret.key example.so --name example --version 1.2.3 ${_pass})
    set(_key_status ${_status})
    file(CHMOD "${WORK}/secret.key" PERMISSIONS OWNER_READ OWNER_WRITE)
    file(CHMOD "${WORK}/pass.txt" PERMISSIONS OWNER_READ OWNER_WRITE
         GROUP_READ WORLD_READ)
    _dkey(sign secret.key example.so --name example --version 1.2.3 ${_pass})
    _check("secret_readable" _key_status EQUAL 1 AND _status EQUAL 1)
    file(CHMOD "${WORK}/pass.txt" PERMISSIONS OWNER_READ OWNER_WRITE)
endif()

# usage
_dkey()
_check("usage_none" _status EQUAL 2)
_dkey(frobnicate)
_check("usage_command" _status EQUAL 2)
_dkey(keygen another.key another_public.key)
_check("usage_keygen_gone" _status EQUAL 2 AND
       NOT EXISTS "${WORK}/another.key")
_dkey(sign secret.key example.so --version 1.2.3 ${_pass})
_check("usage_no_name" _status EQUAL 2)
_dkey(attach public.key example.so)
_check("usage_attach" _status EQUAL 2)
_dkey(env --backend nope)
_check("usage_backend" _status EQUAL 2)
_dkey(env)
string(FIND "${_output}" "builtin" _at)
_check("env" _status EQUAL 0 AND _at GREATER -1)

file(REMOVE_RECURSE "${WORK}")

if (_failures GREATER 0)
    message(FATAL_ERROR "FAIL dkey: ${_failures} check(s) failed")
endif()

message(STATUS "dkey: every check held")
