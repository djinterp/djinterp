/*******************************************************************************
* djinterp [net]                                                  ftp_endpoint.h
*
* FTP data-connection endpoints: PORT, PASV, EPRT, and EPSV.
*   Parses and formats the address-and-port encodings of RFC 959 and RFC 2428
* for active and passive transfers, over IPv4 and IPv6.
*
* HOW TO USE
* ----------
*     #include "djinterp/modules/net/c/ftp/ftp_endpoint.h"
*     struct dj_ftp_endpoint e;
*     d_ftp_parse_epsv(reply.text.data, reply.text.length, &e);
*   and d_ftp_parse_pasv, _port and _eprt for the others; the format calls write
* the matching argument or reply. Nothing here performs I/O or allocates:
* parsers return spans into the caller's memory, and writers fill a
* dj_ftp_buffer the caller set up with d_ftp_buffer_init, unchanged on failure.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/net/c/ftp/ftp_endpoint.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.26
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONSTANTS
    ---------
    1.  Buffer sizes
         1.  D_FTP_ADDRESS_SIZE
         2.  D_FTP_PORT_ARGUMENT_SIZE
         3.  D_FTP_EPRT_ARGUMENT_SIZE
2.  TYPES
    -----
    1.  Data connections
         1.  dj_ftp_data_mode
         2.  dj_ftp_address_family
         3.  dj_ftp_endpoint
3.  DATA CONNECTIONS
    ----------------
    1.  Parsing
    2.  Formatting
*/

#ifndef DJINTERP_C_NET_FTP_ENDPOINT_H
#define DJINTERP_C_NET_FTP_ENDPOINT_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../c/djinterp.h"  // framework root
#include "./ftp_common.h"            // dj_ftp_error, dj_ftp_buffer
#include "./ftp_endpoint_codes.h"    // its enums' values
// re_std
#include "../../../../../re_std/c/cstdint/dstdint.h"  // uint16_t


// linkage: declared inside D_EXTERN_C_BEGIN / D_EXTERN_C_END so that C++
// translation units link against the C definitions in ftp_endpoint.c.
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CONSTANTS
//==============================================================================

// 1.1    Buffer sizes
//------------------------------------------------------------------------------
// 1.1.1
// D_FTP_ADDRESS_SIZE
//   constant: bytes for a textual IPv4 or IPv6 address and its terminator;
// the same as INET6_ADDRSTRLEN.
#define D_FTP_ADDRESS_SIZE       46

// 1.1.2
// D_FTP_PORT_ARGUMENT_SIZE
//   constant: bytes for the longest PORT argument, "255,255,255,255,255,255",
// and its terminator.
#define D_FTP_PORT_ARGUMENT_SIZE 24

// 1.1.3
// D_FTP_EPRT_ARGUMENT_SIZE
//   constant: bytes for the longest EPRT argument - a 45-character IPv6
// address, a five-digit port, the protocol digit, and four delimiters - and
// its terminator.
#define D_FTP_EPRT_ARGUMENT_SIZE 56


//==============================================================================
// 2.  TYPES
//==============================================================================

// 2.1    Data connections
//------------------------------------------------------------------------------
// 2.1.1
// dj_ftp_data_mode
//   enum: how the data connection is established. Passive modes have the
// client connect to the server and survive client-side NAT and firewalls;
// active modes have the server connect back to the client.
enum dj_ftp_data_mode
{
    D_FTP_DATA_PASSIVE_AUTO = 0,  // EPSV, falling back to PASV
    D_FTP_DATA_PASSIVE,           // PASV only (IPv4)
    D_FTP_DATA_EXTENDED_PASSIVE,  // EPSV only
    D_FTP_DATA_ACTIVE_AUTO,       // EPRT, falling back to PORT
    D_FTP_DATA_ACTIVE,            // PORT only (IPv4)
    D_FTP_DATA_EXTENDED_ACTIVE    // EPRT only
};

// 2.1.2
// dj_ftp_address_family
//   enum: an endpoint's address family; the values are RFC 2428's network
// protocol numbers. Values: ftp_endpoint_codes.h, 1.
enum dj_ftp_address_family
{
    D_FTP_FAMILY_NONE = D_FTP_FAMILY_NONE_V,
    D_FTP_FAMILY_IPV4 = D_FTP_FAMILY_IPV4_V,
    D_FTP_FAMILY_IPV6 = D_FTP_FAMILY_IPV6_V
};

// 2.1.3
// dj_ftp_endpoint
//   struct: the address and port of a data connection, as carried by PASV,
// EPSV, PORT, and EPRT. The address stays textual, ready for getaddrinfo()
// or inet_pton() in whichever backend opens the connection.
struct dj_ftp_endpoint
{
    enum dj_ftp_address_family family;                       // see above
    uint16_t                   port;                         // host order
    char                       address[D_FTP_ADDRESS_SIZE];  // text or ""
};


//==============================================================================
// 3.  DATA CONNECTIONS
//==============================================================================
// PASV and PORT carry an IPv4 address and a port as six decimal bytes; EPSV
// carries a port alone, and EPRT an address of either family (RFC 2428).
// Clients should connect to the control connection's peer rather than to a
// PASV address, which is often private or spoofed; see ignore_pasv_address
// in dj_ftp_options.

// 3.1    Parsing
//------------------------------------------------------------------------------
/**
 * @brief Extracts the endpoint from the text of a 227 reply.
 *
 * The tuple's position in the text is not standardized (RFC 1123 4.1.2.6),
 * so every run of digits is tried until one begins a valid tuple.
 *
 * @param[in]  _text   the reply text.
 * @param[in]  _length its length in bytes.
 * @param[out] _out    the IPv4 endpoint.
 * @return D_FTP_OK, D_FTP_ERROR_INVALID_ARGUMENT, or D_FTP_ERROR_MALFORMED.
 */
enum dj_ftp_error
d_ftp_parse_pasv(
    const char*             _text,
    size_t                  _length,
    struct dj_ftp_endpoint* _out
);

/**
 * @brief Extracts the port from the text of a 229 reply, "(|||port|)".
 *
 * @param[in]  _text   the reply text.
 * @param[in]  _length its length in bytes.
 * @param[out] _out    an endpoint of family D_FTP_FAMILY_NONE: connect to
 *                     the control connection's peer on that port.
 * @return D_FTP_OK, D_FTP_ERROR_INVALID_ARGUMENT, or D_FTP_ERROR_MALFORMED.
 */
enum dj_ftp_error
d_ftp_parse_epsv(
    const char*             _text,
    size_t                  _length,
    struct dj_ftp_endpoint* _out
);

/**
 * @brief Parses a PORT argument, "h1,h2,h3,h4,p1,p2", for a server.
 *
 * @param[in]  _text   the argument.
 * @param[in]  _length its length in bytes.
 * @param[out] _out    the IPv4 endpoint.
 * @return D_FTP_OK, D_FTP_ERROR_INVALID_ARGUMENT, or D_FTP_ERROR_MALFORMED.
 */
enum dj_ftp_error
d_ftp_parse_port(
    const char*             _text,
    size_t                  _length,
    struct dj_ftp_endpoint* _out
);

/**
 * @brief Parses an EPRT argument, "|proto|address|port|", for a server.
 *
 * @param[in]  _text   the argument.
 * @param[in]  _length its length in bytes.
 * @param[out] _out    the endpoint.
 * @return D_FTP_OK, D_FTP_ERROR_INVALID_ARGUMENT, D_FTP_ERROR_MALFORMED, or
 *         D_FTP_ERROR_PROTOCOL_UNSUPPORTED for a network protocol other
 *         than 1 or 2 (reply 522).
 */
enum dj_ftp_error
d_ftp_parse_eprt(
    const char*             _text,
    size_t                  _length,
    struct dj_ftp_endpoint* _out
);

// 3.2    Formatting
//------------------------------------------------------------------------------
// each appends to `_out` and returns D_FTP_OK, D_FTP_ERROR_INVALID_ARGUMENT
// for an endpoint the encoding cannot carry (a zero port always; any family
// but IPv4 for PORT and PASV), or D_FTP_ERROR_BUFFER_TOO_SMALL. The PORT and
// EPRT forms are command arguments; the PASV and EPSV forms are reply texts,
// "Entering Passive Mode (h1,h2,h3,h4,p1,p2)." and
// "Entering Extended Passive Mode (|||port|)".
/**
 * @brief Appends an endpoint as PORT's argument.
 *
 * @param[in]     _endpoint  the endpoint.
 * @param[in,out] _out       the buffer appended to.
 * @return D_FTP_OK; D_FTP_ERROR_INVALID_ARGUMENT for an endpoint the encoding
 *         cannot carry: a zero port, or any family but IPv4; or
 *         D_FTP_ERROR_BUFFER_TOO_SMALL.
 */
enum dj_ftp_error
d_ftp_format_port(
    const struct dj_ftp_endpoint* _endpoint,
    struct dj_ftp_buffer*         _out
);

/**
 * @brief Appends an endpoint as EPRT's argument.
 *
 * @param[in]     _endpoint  the endpoint.
 * @param[in,out] _out       the buffer appended to.
 * @return D_FTP_OK; D_FTP_ERROR_INVALID_ARGUMENT for an endpoint the encoding
 *         cannot carry: a zero port; or D_FTP_ERROR_BUFFER_TOO_SMALL.
 */
enum dj_ftp_error
d_ftp_format_eprt(
    const struct dj_ftp_endpoint* _endpoint,
    struct dj_ftp_buffer*         _out
);

/**
 * @brief Appends an endpoint as PASV's reply text: "Entering Passive Mode
 *        (h1,h2,h3,h4,p1,p2)."
 *
 * @param[in]     _endpoint  the endpoint.
 * @param[in,out] _out       the buffer appended to.
 * @return D_FTP_OK; D_FTP_ERROR_INVALID_ARGUMENT for an endpoint the encoding
 *         cannot carry: a zero port, or any family but IPv4; or
 *         D_FTP_ERROR_BUFFER_TOO_SMALL.
 */
enum dj_ftp_error
d_ftp_format_pasv(
    const struct dj_ftp_endpoint* _endpoint,
    struct dj_ftp_buffer*         _out
);

/**
 * @brief Appends an endpoint as EPSV's reply text: "Entering Extended Passive
 *        Mode (|||port|)"
 *
 * @param[in]     _endpoint  the endpoint.
 * @param[in,out] _out       the buffer appended to.
 * @return D_FTP_OK; D_FTP_ERROR_INVALID_ARGUMENT for an endpoint the encoding
 *         cannot carry: a zero port; or D_FTP_ERROR_BUFFER_TOO_SMALL.
 */
enum dj_ftp_error
d_ftp_format_epsv(
    const struct dj_ftp_endpoint* _endpoint,
    struct dj_ftp_buffer*         _out
);

D_EXTERN_C_END


#endif  // DJINTERP_C_NET_FTP_ENDPOINT_H
