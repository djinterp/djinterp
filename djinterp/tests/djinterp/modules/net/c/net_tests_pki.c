/*******************************************************************************
* djinterp [net]                                                 net_tests_pki.c
*
* The certificates net's TLS suites are tested with, made for each run.
*   Every key is P-256 and every certificate is signed with SHA-256: a CA, a
* server certificate from it for localhost and 127.0.0.1, a client
* certificate from it, an expired server certificate from it, and a server
* certificate from a second CA that the tests never trust. Each valid one is
* good from a day ago to a week ahead, so nothing in a suite expires, and
* nothing private is kept in the tree. The files go to a fresh directory
* in the one c/filesys gives for temporary files, and leave with it.
* OpenSSL writes them itself, through a BIO, so no C runtime's FILE crosses
* into its library. The TLS, STARTTLS and SMTP suites share it; it began as
* STARTTLS's own.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/net/c/net_tests_pki.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.07
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./net_tests_pki.h"  // corresponding header
// std
#include <errno.h>    // errno, EEXIST
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
#include <string.h>   // memset
// djinterp
#include "../../../../../inc/djinterp/c/filesys/file_desc.h"  // d_file_close_fd
#include "../../../../../inc/djinterp/c/filesys/file_dir.h"   // d_dir_create,
                                                              // d_dir_entry_path,
                                                              // d_dir_remove_all
#include "../../../../../inc/djinterp/c/filesys/file_ops.h"   // d_file_remove
#include "../../../../../inc/djinterp/c/filesys/file_temp.h"  // d_dir_temp,
                                                              // d_file_temp_create

#if (D_ENV_TLS_HAS_OPENSSL == 1)

// openssl
#include <openssl/asn1.h>     // ASN1_INTEGER_set, ASN1_TIME
#include <openssl/bio.h>      // BIO, BIO_new_file, BIO_free
#include <openssl/ec.h>       // EVP_PKEY_CTX_set_ec_paramgen_curve_nid
#include <openssl/evp.h>      // EVP_PKEY, EVP_PKEY_CTX, EVP_sha256
#include <openssl/obj_mac.h>  // NID_*
#include <openssl/pem.h>      // PEM_write_PrivateKey, PEM_write_X509
#include <openssl/x509.h>     // X509, X509_NAME, X509_sign
#include <openssl/x509v3.h>   // X509V3_CTX, X509V3_EXT_conf_nid


// dj_tests_net_pki_extension
//   struct: one X.509 extension, as an NID and its value in OpenSSL's
// configuration syntax; an NID of 0 ends a list.
struct dj_tests_net_pki_extension
{
    int         nid;
    const char* value;
};

// dj_internal_tests_net_pki_ca_extensions
//   constant: what makes a certificate a CA.
static const struct dj_tests_net_pki_extension
dj_internal_tests_net_pki_ca_extensions[] =
{
    { NID_basic_constraints,      "critical,CA:TRUE" },
    { NID_key_usage,              "critical,keyCertSign,cRLSign" },
    { NID_subject_key_identifier, "hash" },
    { 0,                          NULL }
};

// dj_internal_tests_net_pki_server_extensions
//   constant: a TLS server's certificate for localhost and 127.0.0.1.
static const struct dj_tests_net_pki_extension
dj_internal_tests_net_pki_server_extensions[] =
{
    { NID_basic_constraints,        "critical,CA:FALSE" },
    { NID_key_usage,                "critical,digitalSignature" },
    { NID_ext_key_usage,            "serverAuth" },
    { NID_subject_alt_name,         "DNS:localhost,IP:127.0.0.1" },
    { NID_subject_key_identifier,   "hash" },
    { NID_authority_key_identifier, "keyid:always" },
    { 0,                            NULL }
};

// dj_internal_tests_net_pki_client_extensions
//   constant: a TLS client's certificate.
static const struct dj_tests_net_pki_extension
dj_internal_tests_net_pki_client_extensions[] =
{
    { NID_basic_constraints,        "critical,CA:FALSE" },
    { NID_key_usage,                "critical,digitalSignature" },
    { NID_ext_key_usage,            "clientAuth" },
    { NID_subject_key_identifier,   "hash" },
    { NID_authority_key_identifier, "keyid:always" },
    { 0,                            NULL }
};

// dj_tests_net_pki_validity
//   struct: when a certificate is good, in days from now.
struct dj_tests_net_pki_validity
{
    int from;
    int until;
};

/**
 * @brief A fresh P-256 key, or NULL.
 *
 * @return the key, for EVP_PKEY_free; NULL when it cannot be made.
 */
static
EVP_PKEY*
d_tests_net_pki_key(void)
{
    EVP_PKEY*     key     = NULL;
    EVP_PKEY_CTX* context = EVP_PKEY_CTX_new_id(EVP_PKEY_EC,
                                                NULL);

    // a P-256 key, in OpenSSL's steps; any can fail
    if ( (!context)                            ||
         (EVP_PKEY_keygen_init(context) <= 0)  ||
         (EVP_PKEY_CTX_set_ec_paramgen_curve_nid(context,
                                                 NID_X9_62_prime256v1) <=
          0)                                   ||
         (EVP_PKEY_keygen(context,
                          &key) <= 0) )
    {
        EVP_PKEY_free(key);
        key = NULL;
    }

    EVP_PKEY_CTX_free(context);

    return key;
}

/**
 * @brief Adds `_extensions` to `_certificate`, which `_issuer` signs; a CA
 *        signs itself.
 *
 * @param[in,out] _certificate  the certificate.
 * @param[in]     _issuer       its issuer.
 * @param[in]     _extensions   the extensions.
 * @return true when added; false otherwise.
 */
static
bool
d_tests_net_pki_extend(
    X509*                                    _certificate,
    X509*                                    _issuer,
    const struct dj_tests_net_pki_extension* _extensions
)
{
    X509V3_CTX context = {0};
    bool       added   = true;

    memset(&context,
           0,
           sizeof(context));
    X509V3_set_ctx(&context,
                   (_issuer) ? _issuer : _certificate,
                   _certificate,
                   NULL,
                   NULL,
                   0);

    // each extension in order, until one fails
    for (size_t i = 0;
         ( (added)                   &&
           (_extensions[i].nid != 0) );
         ++i)
    {
        X509_EXTENSION* extension = X509V3_EXT_conf_nid(NULL,
                                                        &context,
                                                        _extensions[i].nid,
                                                        _extensions[i].value);

        added = ( (extension != NULL) &&
                  (X509_add_ext(_certificate,
                                extension,
                                -1) == 1) );
        X509_EXTENSION_free(extension);
    }

    return added;
}

// dj_tests_net_pki_profile
//   struct: what one certificate says: its subject's common name, its serial
// number, when it is good, and its extensions.
struct dj_tests_net_pki_profile
{
    const char*                              name;
    long                                     serial;
    struct dj_tests_net_pki_validity         validity;
    const struct dj_tests_net_pki_extension* extensions;
};

// dj_tests_net_pki_signer
//   struct: who signs a certificate: its issuer's certificate and key, both
// NULL for a certificate that signs itself.
struct dj_tests_net_pki_signer
{
    X509*     certificate;
    EVP_PKEY* key;
};

/**
 * @brief A certificate for `_key` as `_profile` describes it, signed by
 *        `_signer`, or by `_key` itself when the signer is empty.
 *
 * @param[in,out] _key      the key.
 * @param[in]     _profile  what the certificate says.
 * @param[in]     _signer   who signs it; empty for `_key` itself.
 * @return the certificate, for X509_free; NULL on any failure.
 */
static
X509*
d_tests_net_pki_certificate(
    EVP_PKEY*                              _key,
    const struct dj_tests_net_pki_profile* _profile,
    struct dj_tests_net_pki_signer         _signer
)
{
    X509* certificate = X509_new();

    if (!certificate)
    {
        return NULL;
    }

    X509_NAME* subject = X509_get_subject_name(certificate);
    X509_NAME* issuer  = (_signer.certificate)
                             ? X509_get_subject_name(_signer.certificate)
                             : subject;
    bool       built   =
        ( (X509_set_version(certificate,
                            2) == 1)                 &&
          (ASN1_INTEGER_set(X509_get_serialNumber(certificate),
                            _profile->serial) == 1)  &&
          (X509_time_adj_ex(X509_getm_notBefore(certificate),
                            _profile->validity.from,
                            0,
                            NULL) != NULL)           &&
          (X509_time_adj_ex(X509_getm_notAfter(certificate),
                            _profile->validity.until,
                            0,
                            NULL) != NULL)           &&
          (X509_set_pubkey(certificate,
                           _key) == 1)               &&
          (X509_NAME_add_entry_by_txt(subject,
                                      "CN",
                                      MBSTRING_ASC,
                                      (const unsigned char*)_profile->name,
                                      -1,
                                      -1,
                                      0) == 1)       &&
          (X509_set_issuer_name(certificate,
                                issuer) == 1) );

    built = ( (built)                                         &&
              (d_tests_net_pki_extend(certificate,
                                      _signer.certificate,
                                      _profile->extensions))  &&
              (X509_sign(certificate,
                         (_signer.key) ? _signer.key : _key,
                         EVP_sha256()) > 0) );

    if (!built)
    {
        X509_free(certificate);

        return NULL;
    }

    return certificate;
}

/**
 * @brief `_file` in `_directory`, with the running platform's separator, into
 *        `_out`; false if it does not fit.
 *
 * @param[out] _out        receives the path, terminated.
 * @param[in]  _capacity   the size of `_out`.
 * @param[in]  _directory  the directory.
 * @param[in]  _file       the file's name.
 * @return true when it fits; false otherwise.
 */
static
bool
d_tests_net_pki_path(
    char*       _out,
    size_t      _capacity,
    const char* _directory,
    const char* _file
)
{
    return (d_dir_entry_path(_out,
                             _capacity,
                             _directory,
                             _file) != NULL);
}

/**
 * @brief Writes a certificate, or with `_certificate` NULL a private key, as
 *        PEM, through a BIO OpenSSL opens itself: a FILE from this program's C
 *        runtime handed to OpenSSL's library is one runtime's stream read by
 *        another on Windows, where the two need not be the same.
 *
 * @param[in]     _path         where to write.
 * @param[in,out] _certificate  the certificate; NULL to write the key.
 * @param[in,out] _key          the key.
 * @return true when written and flushed; false otherwise.
 */
static
bool
d_tests_net_pki_write(
    const char* _path,
    X509*       _certificate,
    EVP_PKEY*   _key
)
{
    BIO* const file = BIO_new_file(_path,
                                   "w");

    if (!file)
    {
        return false;
    }

    const bool written = (_certificate)
                             ? (PEM_write_bio_X509(file,
                                                   _certificate) == 1)
                             : (PEM_write_bio_PrivateKey(file,
                                                         _key,
                                                         NULL,
                                                         NULL,
                                                         0,
                                                         NULL,
                                                         NULL) == 1);

    // what is still buffered written out, then the file closed
    const bool flushed = (BIO_flush(file) == 1);

    (void)BIO_free(file);

    return ( (written) &&
             (flushed) );
}

// dj_tests_net_pki_parts
//   struct: the keys and certificates of one PKI, while it is being made.
struct dj_tests_net_pki_parts
{
    EVP_PKEY* ca_key;
    EVP_PKEY* rogue_ca_key;
    EVP_PKEY* server_key;
    EVP_PKEY* client_key;
    EVP_PKEY* expired_key;
    EVP_PKEY* rogue_key;
    X509*     ca;
    X509*     rogue_ca;
    X509*     server;
    X509*     client;
    X509*     expired;
    X509*     rogue;
};

/**
 * @brief Makes every key; false if any one failed.
 *
 * @param[in,out] _parts  the keys and certificates.
 * @return true when every one was made; false otherwise.
 */
static
bool
d_tests_net_pki_keys(
    struct dj_tests_net_pki_parts* _parts
)
{
    _parts->ca_key       = d_tests_net_pki_key();
    _parts->rogue_ca_key = d_tests_net_pki_key();
    _parts->server_key   = d_tests_net_pki_key();
    _parts->client_key   = d_tests_net_pki_key();
    _parts->expired_key  = d_tests_net_pki_key();
    _parts->rogue_key    = d_tests_net_pki_key();

    return ( (_parts->ca_key)        &&
             (_parts->rogue_ca_key)  &&
             (_parts->server_key)    &&
             (_parts->client_key)    &&
             (_parts->expired_key)   &&
             (_parts->rogue_key) );
}

/**
 * @brief Makes the two CAs, each signing itself; false if either failed.
 *
 * @param[in,out] _parts  the keys and certificates.
 * @return true when both were made; false otherwise.
 */
static
bool
d_tests_net_pki_authorities(
    struct dj_tests_net_pki_parts* _parts
)
{
    const struct dj_tests_net_pki_signer  itself  =
    {
        .certificate = NULL,
        .key         = NULL
    };
    const struct dj_tests_net_pki_profile trusted =
    {
        .name       = "djinterp test CA",
        .serial     = 1,
        .validity   = { .from = -1, .until = 7 },
        .extensions = dj_internal_tests_net_pki_ca_extensions
    };
    const struct dj_tests_net_pki_profile rogue   =
    {
        .name       = "djinterp untrusted CA",
        .serial     = 2,
        .validity   = { .from = -1, .until = 7 },
        .extensions = dj_internal_tests_net_pki_ca_extensions
    };

    _parts->ca       = d_tests_net_pki_certificate(_parts->ca_key,
                                                   &trusted,
                                                   itself);
    _parts->rogue_ca = d_tests_net_pki_certificate(_parts->rogue_ca_key,
                                                   &rogue,
                                                   itself);

    return ( (_parts->ca) &&
             (_parts->rogue_ca) );
}

/**
 * @brief Makes the four end certificates: the server's, the client's, and the
 *        expired one from the trusted CA, and the server's from the untrusted
 *        one; false if any failed.
 *
 * @param[in,out] _parts  the keys and certificates.
 * @return true when all four were made; false otherwise.
 */
static
bool
d_tests_net_pki_leaves(
    struct dj_tests_net_pki_parts* _parts
)
{
    const struct dj_tests_net_pki_signer  ca       = { _parts->ca,
                                                       _parts->ca_key };
    const struct dj_tests_net_pki_signer  rogue    = { _parts->rogue_ca,
                                                       _parts->rogue_ca_key };
    const struct dj_tests_net_pki_profile server   =
    {
        .name       = "localhost",
        .serial     = 3,
        .validity   = { .from = -1, .until = 7 },
        .extensions = dj_internal_tests_net_pki_server_extensions
    };
    const struct dj_tests_net_pki_profile client   =
    {
        .name       = "client.example",
        .serial     = 4,
        .validity   = { .from = -1, .until = 7 },
        .extensions = dj_internal_tests_net_pki_client_extensions
    };
    struct dj_tests_net_pki_profile       expired  = server;
    struct dj_tests_net_pki_profile       impostor = server;

    expired.serial   = 5;
    expired.validity = (struct dj_tests_net_pki_validity){ .from  = -10,
                                                           .until = -3 };
    impostor.serial  = 6;
    _parts->server   = d_tests_net_pki_certificate(_parts->server_key,
                                                   &server,
                                                   ca);
    _parts->client   = d_tests_net_pki_certificate(_parts->client_key,
                                                   &client,
                                                   ca);
    _parts->expired  = d_tests_net_pki_certificate(_parts->expired_key,
                                                   &expired,
                                                   ca);
    _parts->rogue    = d_tests_net_pki_certificate(_parts->rogue_key,
                                                   &impostor,
                                                   rogue);

    return ( (_parts->server)   &&
             (_parts->client)   &&
             (_parts->expired)  &&
             (_parts->rogue) );
}

/**
 * @brief Makes every key and certificate; false if any one failed.
 *
 * @param[in,out] _parts  the keys and certificates.
 * @return true when every one was made; false otherwise.
 *
 * What was made is in `_parts` either way, for d_tests_net_pki_free.
 */
static
bool
d_tests_net_pki_build(
    struct dj_tests_net_pki_parts* _parts
)
{
    return ( (d_tests_net_pki_keys(_parts))         &&
             (d_tests_net_pki_authorities(_parts))  &&
             (d_tests_net_pki_leaves(_parts)) );
}

/**
 * @brief Frees whatever d_tests_net_pki_build made; each free accepts NULL.
 *
 * @param[in,out] _parts  the keys and certificates; freed.
 */
static
void
d_tests_net_pki_free(
    struct dj_tests_net_pki_parts* _parts
)
{
    X509_free(_parts->ca);
    X509_free(_parts->rogue_ca);
    X509_free(_parts->server);
    X509_free(_parts->client);
    X509_free(_parts->expired);
    X509_free(_parts->rogue);
    EVP_PKEY_free(_parts->ca_key);
    EVP_PKEY_free(_parts->rogue_ca_key);
    EVP_PKEY_free(_parts->server_key);
    EVP_PKEY_free(_parts->client_key);
    EVP_PKEY_free(_parts->expired_key);
    EVP_PKEY_free(_parts->rogue_key);

    return;
}

/**
 * @brief Names every file in `_pki->directory`.
 *
 * @param[in,out] _pki  the files; their paths written.
 * @return true when every path fits; false otherwise.
 */
static
bool
d_tests_net_pki_paths(
    struct dj_tests_net_pki* _pki
)
{
    const char* const directory = _pki->directory;

    return ( (d_tests_net_pki_path(_pki->ca,
                                   sizeof(_pki->ca),
                                   directory,
                                   "ca.pem"))       &&
             (d_tests_net_pki_path(_pki->server_cert,
                                   sizeof(_pki->server_cert),
                                   directory,
                                   "server.pem"))   &&
             (d_tests_net_pki_path(_pki->server_key,
                                   sizeof(_pki->server_key),
                                   directory,
                                   "server.key"))   &&
             (d_tests_net_pki_path(_pki->client_cert,
                                   sizeof(_pki->client_cert),
                                   directory,
                                   "client.pem"))   &&
             (d_tests_net_pki_path(_pki->client_key,
                                   sizeof(_pki->client_key),
                                   directory,
                                   "client.key"))   &&
             (d_tests_net_pki_path(_pki->expired_cert,
                                   sizeof(_pki->expired_cert),
                                   directory,
                                   "expired.pem"))  &&
             (d_tests_net_pki_path(_pki->expired_key,
                                   sizeof(_pki->expired_key),
                                   directory,
                                   "expired.key"))  &&
             (d_tests_net_pki_path(_pki->rogue_cert,
                                   sizeof(_pki->rogue_cert),
                                   directory,
                                   "rogue.pem"))    &&
             (d_tests_net_pki_path(_pki->rogue_key,
                                   sizeof(_pki->rogue_key),
                                   directory,
                                   "rogue.key")) );
}

/**
 * @brief A fresh directory for the files, its path into `_out`, in the one
 *        c/filesys gives for temporary files. d_file_temp_create claims a name
 *        no file has; the file is let go, and the name made a directory at
 *        once, on POSIX for its owner alone.
 *
 * @param[out] _out       receives the path, terminated.
 * @param[in]  _capacity  the size of `_out`.
 * @return true when made; false otherwise.
 *
 * Should anything take the name in between, the directory's creation fails with
 * EEXIST, since it never follows a link, and another name is claimed.
 */
static
bool
d_tests_net_pki_directory(
    char*  _out,
    size_t _capacity
)
{
    char base[256] = {0};

    // the directory temporary files go in
    if (d_dir_temp(base,
                   sizeof(base)) == NULL)
    {
        return false;
    }

    // a name no file has, made this run's directory
    for (unsigned attempt = 0u; attempt < 100u; ++attempt)
    {
        int descriptor = -1;

        if (!d_tests_net_pki_path(_out,
                                  _capacity,
                                  base,
                                  "d_net_pki_XXXXXX"))
        {
            return false;
        }

        descriptor = d_file_temp_create(_out);

        // the name taken as a file, so no other run takes it
        if (descriptor < 0)
        {
            return false;
        }

        (void)d_file_close_fd(descriptor);

        // then given up, for the directory to have it
        if (d_file_remove(_out) != 0)
        {
            return false;
        }

        if (d_dir_create(_out,
                         S_IRWXU) == 0)
        {
            return true;
        }

        // only another run's directory, taken in between, is tried again
        if (errno != EEXIST)
        {
            return false;
        }
    }

    return false;
}

/*
d_tests_net_pki_make
  The directory first, then the keys and certificates, then the files; a
failure part-way removes whatever was written.
*/
bool
d_tests_net_pki_make(
    struct dj_tests_net_pki* _pki
)
{
    struct dj_tests_net_pki_parts parts =
    {
        .ca_key = NULL
    };
    memset(_pki,
           0,
           sizeof(*_pki));

    if (!d_tests_net_pki_directory(_pki->directory,
                                   sizeof(_pki->directory)))
    {
        _pki->directory[0] = '\0';

        return false;
    }

    const bool made =
        ( (d_tests_net_pki_paths(_pki))               &&
          (d_tests_net_pki_build(&parts))             &&
          (d_tests_net_pki_write(_pki->ca,
                                 parts.ca,
                                 NULL))               &&
          (d_tests_net_pki_write(_pki->server_cert,
                                 parts.server,
                                 NULL))               &&
          (d_tests_net_pki_write(_pki->server_key,
                                 NULL,
                                 parts.server_key))   &&
          (d_tests_net_pki_write(_pki->client_cert,
                                 parts.client,
                                 NULL))               &&
          (d_tests_net_pki_write(_pki->client_key,
                                 NULL,
                                 parts.client_key))   &&
          (d_tests_net_pki_write(_pki->expired_cert,
                                 parts.expired,
                                 NULL))               &&
          (d_tests_net_pki_write(_pki->expired_key,
                                 NULL,
                                 parts.expired_key))  &&
          (d_tests_net_pki_write(_pki->rogue_cert,
                                 parts.rogue,
                                 NULL))               &&
          (d_tests_net_pki_write(_pki->rogue_key,
                                 NULL,
                                 parts.rogue_key)) );

    d_tests_net_pki_free(&parts);

    if (!made)
    {
        d_tests_net_pki_remove(_pki);
    }

    return made;
}

#else  // D_ENV_TLS_HAS_OPENSSL

/*
d_tests_net_pki_make
  Without an OpenSSL-family library there is nothing to make certificates
with, and nothing that would use them.
*/
bool
d_tests_net_pki_make(
    struct dj_tests_net_pki* _pki
)
{
    memset(_pki,
           0,
           sizeof(*_pki));

    return false;
}

#endif  // D_ENV_TLS_HAS_OPENSSL

/*
d_tests_net_pki_remove
  Removes the directory and everything in it, following no link: the files
that were written, and nothing else, since nothing else was made there.
*/
void
d_tests_net_pki_remove(
    const struct dj_tests_net_pki* _pki
)
{
    // nothing made, nothing to remove
    if (_pki->directory[0] != '\0')
    {
        (void)d_dir_remove_all(_pki->directory);
    }

    return;
}
