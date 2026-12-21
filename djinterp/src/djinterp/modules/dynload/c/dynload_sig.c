/*******************************************************************************
* djinterp [dynload]                                               dynload_sig.c
*
*   A module's signature (dynload_sig.h): its strict reading, its
* verification, its writing, and the versions it names.
*   Reading walks the text once, byte by byte, within the length it is
* given: every byte must be printable ASCII or a newline, every line must
* be the next one the format expects, and nothing may follow the last. Only
* when the whole text is in shape are its values decoded; any refusal
* leaves the fields zeroed, so no half-read signature is ever used.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/dynload/c/dynload_sig.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/dynload/c/dynload_sig.h"  // corresponding header
// std
#include <stdio.h>   // snprintf
#include <string.h>  // memcmp, memcpy, memset, strlen
// djinterp
#include "../../../../../inc/djinterp/modules/crypto/c/crypto.h"  // Ed25519, hex
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


// D_INTERNAL_DYNLOAD_SIG_FIELDS
//   constant: the fields after the first line, in their order.
static const char* const D_INTERNAL_DYNLOAD_SIG_FIELDS[8] =
{
    "name", "version", "platform", "abi", "size", "sha512", "key", "signature"
};

// dj_internal_dynload_sig_value
//   type: where a field's value lies in the text.
struct dj_internal_dynload_sig_value
{
    const char* text;
    size_t      length;
};

/**
 * @brief Tells whether a character is a lowercase letter or a digit.
 *
 * @param[in] _c  the character.
 * @return 1 or 0.
 */
static int
d_internal_dynload_sig_alnum(
    char _c
)
{
    return ( ( (_c >= 'a') && (_c <= 'z') ) ||
             ( (_c >= '0') && (_c <= '9') ) ) ? 1 : 0;
}

/**
 * @brief Checks a module's name: a lowercase letter, then lowercase
 *        letters, digits and '_', at most D_DYNLOAD_NAME_MAX in all.
 *
 * @param[in] _text    the name.
 * @param[in] _length  its length.
 * @return 1 when it is one.
 */
static int
d_internal_dynload_sig_name(
    const char* _text,
    size_t      _length
)
{
    size_t i;

    if ( (_length == 0)                  ||
         (_length > D_DYNLOAD_NAME_MAX)  ||
         (_text[0] < 'a')                ||
         (_text[0] > 'z') )
    {
        return 0;
    }

    for (i = 1; i < _length; ++i)
    {
        if ( (!d_internal_dynload_sig_alnum(_text[i])) &&
             (_text[i] != '_') )
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief Checks a platform's name: lowercase letters, digits, '_' and '-',
 *        at most D_DYNLOAD_PLATFORM_MAX.
 *
 * @param[in] _text    the name.
 * @param[in] _length  its length.
 * @return 1 when it is one.
 */
static int
d_internal_dynload_sig_platform(
    const char* _text,
    size_t      _length
)
{
    size_t i;

    if ( (_length == 0) ||
         (_length > D_DYNLOAD_PLATFORM_MAX) )
    {
        return 0;
    }

    for (i = 0; i < _length; ++i)
    {
        if ( (!d_internal_dynload_sig_alnum(_text[i]))  &&
             (_text[i] != '_')                          &&
             (_text[i] != '-') )
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief Reads a decimal number in its one spelling: digits, with no
 *        leading zero but in "0".
 *
 * @param[in]  _text    the digits.
 * @param[in]  _length  how many, at most _digits.
 * @param[in]  _digits  the most allowed.
 * @param[out] _value   the number.
 * @return 1 on success, 0 otherwise.
 */
static int
d_internal_dynload_sig_number(
    const char*         _text,
    size_t              _length,
    size_t              _digits,
    unsigned long long* _value
)
{
    unsigned long long value = 0;
    size_t             i;

    if ( (_length == 0)       ||
         (_length > _digits)  ||
         ( (_length > 1) &&
           (_text[0] == '0') ) )
    {
        return 0;
    }

    for (i = 0; i < _length; ++i)
    {
        if ( (_text[i] < '0') ||
             (_text[i] > '9') )
        {
            return 0;
        }

        value = (value * 10u) + (unsigned long long)(_text[i] - '0');
    }

    *_value = value;

    return 1;
}

/**
 * @brief Decodes lowercase hexadecimal of exactly the length asked for.
 *
 * @param[in]  _text    the digits.
 * @param[in]  _length  how many.
 * @param[out] _out     the bytes.
 * @param[in]  _size    how many bytes, half the digits.
 * @return 1 on success, 0 otherwise.
 */
static int
d_internal_dynload_sig_hex(
    const char*    _text,
    size_t         _length,
    unsigned char* _out,
    size_t         _size
)
{
    size_t i;

    if (_length != (2u * _size))
    {
        return 0;
    }

    // lowercase only: one spelling of each signature
    for (i = 0; i < _length; ++i)
    {
        if ( !( ( (_text[i] >= '0') && (_text[i] <= '9') ) ||
                ( (_text[i] >= 'a') && (_text[i] <= 'f') ) ) )
        {
            return 0;
        }
    }

    return (d_crypto_hex_decode(_text, _length, _out, _size) ==
            D_CRYPTO_STATUS_OK) ? 1 : 0;
}

/*
d_dynload_version_parse
  Three numbers, each in its one spelling, joined by single dots.
*/
int
d_dynload_version_parse(
    const char* _text,
    uint32_t*   _parts
)
{
    if ( (!_text) ||
         (!_parts) )
    {
        return D_DYNLOAD_STATUS_INVALID;
    }

    const size_t length = strlen(_text);
    size_t       start  = 0;
    unsigned     part;

    _parts[0] = 0;
    _parts[1] = 0;
    _parts[2] = 0;

    if (length > D_DYNLOAD_VERSION_MAX)
    {
        return D_DYNLOAD_STATUS_MALFORMED;
    }

    for (part = 0; part < 3; ++part)
    {
        size_t             end = start;
        unsigned long long value;

        while ( (end < length) &&
                (_text[end] != '.') )
        {
            ++end;
        }

        // the last part ends the text; the others end at a dot
        if ( ( (part < 2) &&
               (end >= length) )  ||
             ( (part == 2) &&
               (end != length) )  ||
             (!d_internal_dynload_sig_number(_text + start,
                                             end - start,
                                             9,
                                             &value)) )
        {
            _parts[0] = 0;
            _parts[1] = 0;
            _parts[2] = 0;

            return D_DYNLOAD_STATUS_MALFORMED;
        }

        _parts[part] = (uint32_t)value;
        start        = end + 1u;
    }

    return D_DYNLOAD_STATUS_OK;
}

/*
d_dynload_version_compare
  MAJOR, then MINOR, then PATCH.
*/
int
d_dynload_version_compare(
    const uint32_t* _a,
    const uint32_t* _b
)
{
    unsigned i;

    for (i = 0; i < 3; ++i)
    {
        if (_a[i] != _b[i])
        {
            return (_a[i] < _b[i]) ? -1 : 1;
        }
    }

    return 0;
}

/**
 * @brief Splits a signature's text into its fields' values, checking its
 *        form, and finds the length the signature covers.
 *
 * @param[in]  _text           the text.
 * @param[in]  _length         its length.
 * @param[out] _values         eight values.
 * @param[out] _signed_length  the bytes before the signature line.
 * @return 1 when the text is in shape, 0 otherwise.
 */
static int
d_internal_dynload_sig_split(
    const char*                           _text,
    size_t                                _length,
    struct dj_internal_dynload_sig_value* _values,
    size_t*                               _signed_length
)
{
    const size_t magic = strlen(D_DYNLOAD_SIG_MAGIC);
    size_t       at;
    unsigned     field;

    if ( (_length == 0)                                        ||
         (_length > (size_t)D_INTERNAL_DYNLOAD_SIGNATURE_MAX)  ||
         (_text[_length - 1u] != '\n') )
    {
        return 0;
    }

    // printable ASCII and newlines only: no NUL, no carriage return, no tab
    for (at = 0; at < _length; ++at)
    {
        const unsigned char c = (unsigned char)_text[at];

        if ( (c != '\n') &&
             ( (c < 0x20u) ||
               (c > 0x7Eu) ) )
        {
            return 0;
        }
    }

    // the first line, exactly
    if ( (_length <= magic)                                ||
         (memcmp(_text, D_DYNLOAD_SIG_MAGIC, magic) != 0)  ||
         (_text[magic] != '\n') )
    {
        return 0;
    }

    at = magic + 1u;

    // each field, in order: "NAME: VALUE\n", with no space in the value
    for (field = 0; field < 8; ++field)
    {
        const char*  name   = D_INTERNAL_DYNLOAD_SIG_FIELDS[field];
        const size_t prefix = strlen(name);
        size_t       end;

        if ( ((_length - at) < (prefix + 3u))         ||
             (memcmp(_text + at, name, prefix) != 0)  ||
             (_text[at + prefix] != ':')              ||
             (_text[at + prefix + 1u] != ' ') )
        {
            return 0;
        }

        at  += prefix + 2u;
        end  = at;

        while ( (end < _length)       &&
                (_text[end] != '\n')  &&
                (_text[end] != ' ') )
        {
            ++end;
        }

        if ( (end >= _length)      ||
             (_text[end] != '\n')  ||
             (end == at) )
        {
            return 0;
        }

        _values[field].text   = _text + at;
        _values[field].length = end - at;
        at                    = end + 1u;

        // the signature covers everything through the key's line
        if (field == 6)
        {
            *_signed_length = at;
        }
    }

    // nothing after the signature line
    return (at == _length) ? 1 : 0;
}

/**
 * @brief Decodes the values of a signature already split.
 *
 * @param[in]  _values  the eight values.
 * @param[out] _sig     the fields.
 * @return 1 when every value is in shape, 0 otherwise.
 */
static int
d_internal_dynload_sig_decode(
    const struct dj_internal_dynload_sig_value* _values,
    struct dj_dynload_sig*                      _sig
)
{
    unsigned long long abi;
    unsigned long long size;

    if ( (!d_internal_dynload_sig_name(_values[0].text, _values[0].length))  ||
         (_values[1].length > D_DYNLOAD_VERSION_MAX)                         ||
         (!d_internal_dynload_sig_platform(_values[2].text,
                                           _values[2].length))               ||
         (!d_internal_dynload_sig_number(_values[3].text,
                                         _values[3].length,
                                         9,
                                         &abi))                              ||
         (abi == 0)                                                          ||
         (!d_internal_dynload_sig_number(_values[4].text,
                                         _values[4].length,
                                         10,
                                         &size))                             ||
         (size == 0)                                                         ||
         (size > (unsigned long long)D_INTERNAL_DYNLOAD_MODULE_MAX)          ||
         (!d_internal_dynload_sig_hex(_values[5].text,
                                      _values[5].length,
                                      _sig->digest,
                                      sizeof(_sig->digest)))                 ||
         (!d_internal_dynload_sig_hex(_values[6].text,
                                      _values[6].length,
                                      _sig->key,
                                      sizeof(_sig->key)))                    ||
         (!d_internal_dynload_sig_hex(_values[7].text,
                                      _values[7].length,
                                      _sig->signature,
                                      sizeof(_sig->signature))) )
    {
        return 0;
    }

    memcpy(_sig->name, _values[0].text, _values[0].length);
    memcpy(_sig->version, _values[1].text, _values[1].length);
    memcpy(_sig->platform, _values[2].text, _values[2].length);
    _sig->abi  = (uint32_t)abi;
    _sig->size = (size_t)size;

    return (d_dynload_version_parse(_sig->version, _sig->version_parts) ==
            D_DYNLOAD_STATUS_OK) ? 1 : 0;
}

/*
d_dynload_sig_parse
  Split, then decode; any refusal zeroes the fields.
*/
int
d_dynload_sig_parse(
    const char*            _text,
    size_t                 _length,
    struct dj_dynload_sig* _sig
)
{
    if ( (!_text) ||
         (!_sig) )
    {
        return D_DYNLOAD_STATUS_INVALID;
    }

    struct dj_internal_dynload_sig_value values[8];
    size_t                               signed_length = 0;

    memset(_sig, 0, sizeof(*_sig));

    if ( (!d_internal_dynload_sig_split(_text,
                                        _length,
                                        values,
                                        &signed_length)) ||
         (!d_internal_dynload_sig_decode(values, _sig)) )
    {
        memset(_sig, 0, sizeof(*_sig));

        return D_DYNLOAD_STATUS_MALFORMED;
    }

    _sig->signed_length = signed_length;

    return D_DYNLOAD_STATUS_OK;
}

/*
d_dynload_sig_verify
  The text is read again and its fields compared with the ones given, so
that a signature is only ever checked against the text it came from.
*/
int
d_dynload_sig_verify(
    const struct dj_crypto*      _crypto,
    const char*                  _text,
    size_t                       _length,
    const struct dj_dynload_sig* _sig
)
{
    if ( (!_text) ||
         (!_sig) )
    {
        return D_DYNLOAD_STATUS_INVALID;
    }

    struct dj_dynload_sig again;

    if ( (d_dynload_sig_parse(_text, _length, &again) != D_DYNLOAD_STATUS_OK) ||
         (memcmp(&again, _sig, sizeof(again)) != 0) )
    {
        return D_DYNLOAD_STATUS_INVALID;
    }

    return (d_crypto_verify(_crypto,
                            D_CRYPTO_ALG_ED25519,
                            _sig->key,
                            sizeof(_sig->key),
                            _text,
                            _sig->signed_length,
                            _sig->signature,
                            sizeof(_sig->signature)) == D_CRYPTO_STATUS_OK)
               ? D_DYNLOAD_STATUS_OK
               : D_DYNLOAD_STATUS_BAD_SIGNATURE;
}

/**
 * @brief Checks the fields a writer is given.
 *
 * @param[in] _sig  the fields.
 * @return 1 when they are in shape.
 */
static int
d_internal_dynload_sig_fields(
    const struct dj_dynload_sig* _sig
)
{
    uint32_t parts[3];

    return ( (d_internal_dynload_sig_name(_sig->name,
                                          strlen(_sig->name)))          &&
             (d_dynload_version_parse(_sig->version, parts) ==
              D_DYNLOAD_STATUS_OK)                                      &&
             (d_internal_dynload_sig_platform(_sig->platform,
                                              strlen(_sig->platform)))  &&
             (_sig->abi > 0)                                            &&
             (_sig->abi <= 999999999u)                                  &&
             (_sig->size > 0)                                           &&
             (_sig->size <= (size_t)D_INTERNAL_DYNLOAD_MODULE_MAX) ) ? 1 : 0;
}

/*
d_dynload_sig_prepare
  Every line through the key's, from fields checked first; the signature is
neither read nor written.
*/
int
d_dynload_sig_prepare(
    const struct dj_dynload_sig* _sig,
    char*                        _out,
    size_t                       _capacity,
    size_t*                      _length
)
{
    if ( (!_sig)  ||
         (!_out)  ||
         (!_length) )
    {
        return D_DYNLOAD_STATUS_INVALID;
    }

    // the strings must be terminated within their arrays
    if ( (memchr(_sig->name, '\0', sizeof(_sig->name)) == NULL)          ||
         (memchr(_sig->version, '\0', sizeof(_sig->version)) == NULL)    ||
         (memchr(_sig->platform, '\0', sizeof(_sig->platform)) == NULL)  ||
         (!d_internal_dynload_sig_fields(_sig)) )
    {
        return D_DYNLOAD_STATUS_MALFORMED;
    }

    char digest[(2u * D_CRYPTO_SHA512_BYTES) + 1u];
    char key[(2u * D_CRYPTO_ED25519_PUBLIC_BYTES) + 1u];

    if ( (d_crypto_hex_encode(_sig->digest, sizeof(_sig->digest), digest,
                              sizeof(digest)) != D_CRYPTO_STATUS_OK) ||
         (d_crypto_hex_encode(_sig->key, sizeof(_sig->key), key,
                              sizeof(key)) != D_CRYPTO_STATUS_OK) )
    {
        return D_DYNLOAD_STATUS_SYSTEM;
    }

    const int head = snprintf(_out,
                              _capacity,
                              "%s\nname: %s\nversion: %s\nplatform: %s\n"
                              "abi: %lu\nsize: %lu\nsha512: %s\nkey: %s\n",
                              D_DYNLOAD_SIG_MAGIC,
                              _sig->name,
                              _sig->version,
                              _sig->platform,
                              (unsigned long)_sig->abi,
                              (unsigned long)_sig->size,
                              digest,
                              key);

    if ( (head < 0) ||
         ((size_t)head >= _capacity) )
    {
        if (_capacity > 0)
        {
            _out[0] = '\0';
        }

        return D_DYNLOAD_STATUS_TOO_LARGE;
    }

    *_length = (size_t)head;

    return D_DYNLOAD_STATUS_OK;
}

/*
d_dynload_sig_attach
  The signature line is appended after a copy of the prepared text; the
whole is then read and verified as a loader would, and wiped if it fails.
Reading the whole is what checks the prepared part: a text that is not
exactly the eight lines prepare writes makes the whole MALFORMED.
*/
int
d_dynload_sig_attach(
    const struct dj_crypto* _crypto,
    const char*             _prepared,
    size_t                  _prepared_length,
    const unsigned char*    _signature,
    char*                   _out,
    size_t                  _capacity,
    size_t*                 _length,
    struct dj_dynload_sig*  _sig
)
{
    if ( (!_prepared)   ||
         (!_signature)  ||
         (!_out)        ||
         (!_length)     ||
         (_out == _prepared) )
    {
        return D_DYNLOAD_STATUS_INVALID;
    }

    char hex[(2u * D_CRYPTO_ED25519_SIGNATURE_BYTES) + 1u];

    // "signature: ", the digits, "\n", and a NUL
    if ( (_prepared_length >= _capacity) ||
         ((_capacity - _prepared_length) < (11u + sizeof(hex) + 1u)) )
    {
        if (_capacity > 0)
        {
            _out[0] = '\0';
        }

        return D_DYNLOAD_STATUS_TOO_LARGE;
    }

    (void)d_crypto_hex_encode(_signature, D_CRYPTO_ED25519_SIGNATURE_BYTES,
                              hex, sizeof(hex));
    memcpy(_out, _prepared, _prepared_length);
    memcpy(_out + _prepared_length, "signature: ", 11u);
    memcpy(_out + _prepared_length + 11u, hex, sizeof(hex) - 1u);
    _out[_prepared_length + 11u + sizeof(hex) - 1u] = '\n';
    _out[_prepared_length + 11u + sizeof(hex)]      = '\0';

    const size_t          length = _prepared_length + 11u + sizeof(hex);
    struct dj_dynload_sig check;
    int                   status = d_dynload_sig_parse(_out, length, &check);

    // what a loader will do: read it, and verify it
    if (status == D_DYNLOAD_STATUS_OK)
    {
        status = d_dynload_sig_verify(_crypto, _out, length, &check);
    }

    if (status != D_DYNLOAD_STATUS_OK)
    {
        memset(_out, 0, length + 1u);

        return status;
    }

    if (_sig)
    {
        *_sig = check;
    }

    *_length = length;

    return D_DYNLOAD_STATUS_OK;
}

/*
d_dynload_sig_write
  prepare, sign the prepared text, attach: so the text it returns has been
read back and verified, as attach does for a signature made elsewhere.
*/
int
d_dynload_sig_write(
    const struct dj_crypto* _crypto,
    struct dj_dynload_sig*  _sig,
    const unsigned char*    _seed,
    char*                   _out,
    size_t                  _capacity,
    size_t*                 _length
)
{
    if ( (!_sig)   ||
         (!_seed)  ||
         (!_out)   ||
         (!_length) )
    {
        return D_DYNLOAD_STATUS_INVALID;
    }

    char                  prepared[D_INTERNAL_DYNLOAD_SIGNATURE_MAX];
    size_t                prepared_length = 0;
    struct dj_dynload_sig fields          = *_sig;
    int                   status;

    if (d_crypto_sign_public(_crypto,
                             D_CRYPTO_ALG_ED25519,
                             _seed,
                             D_CRYPTO_ED25519_SEED_BYTES,
                             fields.key,
                             sizeof(fields.key)) != D_CRYPTO_STATUS_OK)
    {
        return D_DYNLOAD_STATUS_SYSTEM;
    }

    status = d_dynload_sig_prepare(&fields, prepared, sizeof(prepared),
                                   &prepared_length);

    if (status != D_DYNLOAD_STATUS_OK)
    {
        return status;
    }

    if (d_crypto_sign(_crypto,
                      D_CRYPTO_ALG_ED25519,
                      _seed,
                      D_CRYPTO_ED25519_SEED_BYTES,
                      prepared,
                      prepared_length,
                      fields.signature,
                      sizeof(fields.signature),
                      NULL) != D_CRYPTO_STATUS_OK)
    {
        return D_DYNLOAD_STATUS_SYSTEM;
    }

    status = d_dynload_sig_attach(_crypto, prepared, prepared_length,
                                  fields.signature, _out, _capacity, _length,
                                  _sig);

    return ( (status == D_DYNLOAD_STATUS_OK) ||
             (status == D_DYNLOAD_STATUS_TOO_LARGE) )
               ? status
               : D_DYNLOAD_STATUS_SYSTEM;
}
