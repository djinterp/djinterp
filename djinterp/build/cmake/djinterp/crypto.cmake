# =============================================================================
# djinterp - build/cmake/djinterp/crypto.cmake
#
#   djinterp_c_crypto: the crypto module (modules/crypto/c). djinterp's own
# SHA-2 and Ed25519, HMAC and HKDF over any provider, the providers over
# the system's tools, and the probe of what this machine has. It needs no
# outside library at build time: OpenSSL and libsodium are opened at run
# time, where they are; Windows CNG is linked (bcrypt), and Apple's
# CommonCrypto is part of libSystem.
#   Its export macro is D_CRYPTO_API, so BUILD_SHARED_LIBS makes it shared.
# =============================================================================

set(_djinterp_crypto "${DJINTERP_SRC_ROOT}/djinterp/modules/crypto/c")

djinterp_add_library(djinterp_c_crypto
    API CRYPTO
    SOURCES
        "${_djinterp_crypto}/crypto.c"
        "${_djinterp_crypto}/crypto_builtin.c"
        "${_djinterp_crypto}/crypto_cng.c"
        "${_djinterp_crypto}/crypto_commoncrypto.c"
        "${_djinterp_crypto}/crypto_env.c"
        "${_djinterp_crypto}/crypto_library.c"
        "${_djinterp_crypto}/crypto_openssl.c"
        "${_djinterp_crypto}/crypto_password.c"
        "${_djinterp_crypto}/crypto_random.c"
        "${_djinterp_crypto}/crypto_selftest.c"
        "${_djinterp_crypto}/crypto_sodium.c"
        "${_djinterp_crypto}/ed25519.c"
        "${_djinterp_crypto}/sha2.c"
    LINKS
        ${CMAKE_DL_LIBS})

#   POSIX's names, which glibc and musl hide in strict ISO modes (the C
# guide's rule); on Apple's systems and the BSDs it would hide theirs.
if (WIN32)
    target_link_libraries(djinterp_c_crypto PRIVATE bcrypt)
elseif (UNIX AND NOT APPLE)
    target_compile_definitions(djinterp_c_crypto PRIVATE _XOPEN_SOURCE=700)
endif()
