/*******************************************************************************
* djinterp [desc]                                                     net_desc.h
*
*   desc's describers of net's common types (desc's decisions 34, 68, 82, 118
* and 135): an endpoint (struct dj_net_endpoint), an I/O result
* (dj_net_io_result), a parsed URL (dj_net_url) and an in-memory byte ring
* (dj_net_ring), each a struct dj_desc_type, so d_desc_units_say writes it in
* prose and d_desc_facts as facts. They are desc's, in djinterp_c_desc_of:
* net includes nothing of desc, and a program that describes none of these
* links none of this.
*   Each describer reads the record's fields and calls none of net's
* functions, so the library needs net's headers and none of net's units or
* backends. An I/O result's error reads as d_net_error_string phrases it. A
* URL's parts are spans into its text, which need not end in a terminator;
* each is read by its length. A URL's password, the part of its userinfo
* after the first ':', and its query, which often carries a token, show only
* as far as D_CFG_DESC_OF_NET_SECRETS lets them. None of these types holds a
* lock; a ring is written by one pipe end and read by the other, so describe
* it where neither is moving. The fields each describer reads are recorded
* beside it (section 2), and the layout rows check the records against the
* types and the library's build against the caller's (desc_of.h).
*
* HOW TO USE
* ----------
*   d_desc_units_say(D_DESC_OF(dj_net_endpoint), &endpoint, ring, layers, 0,
* put, context) writes an endpoint in prose: "a TCP endpoint at db.example,
* with port 443"; d_desc_facts(D_DESC_OF(dj_net_url), &url, sink) gives a
* URL's parts as facts, as a log record's might.
*
* OPTIONS
* -------
*   desc's own: desc.ring, desc.layers and the rest; desc.net_endpoint.ring
* and its kin, once d_desc_declare has declared the type.
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_OF, D_CFG_DESC_OF_NET and D_CFG_DESC_OF_NET_SECRETS
* (cfg_desc_of.h); desc's knobs. An endpoint's host is as long as net's
* build makes it (D_NET_HOST_MAX).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/desc/of/net_desc.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DESCRIPTIONS
    ------------
    1.  Addresses and results
         1.  dj_desc_type_dj_net_endpoint
         2.  dj_desc_type_dj_net_io_result
    2.  URLs
         1.  dj_desc_type_dj_net_url
    3.  Memory
         1.  dj_desc_type_dj_net_ring
2.  RECORDS
    -------
3.  LAYOUT
    ------
*/

#ifndef DJINTERP_C_DESC_OF_NET_DESC_H
#define DJINTERP_C_DESC_OF_NET_DESC_H 1

// std
#include <stddef.h>  // NULL, size_t
// djinterp
#include "./desc_of.h"                          // the layout row, the knobs
#include "../../../modules/net/c/net_common.h"  // endpoint, I/O result
#include "../../../modules/net/c/net_url.h"     // URL
#include "../../../modules/net/c/net_memory.h"  // ring


D_EXTERN_C_BEGIN

#if D_INTERNAL_DESC_OF_NET


//==============================================================================
// 1.  DESCRIPTIONS
//==============================================================================

// 1.1    Addresses and results
//------------------------------------------------------------------------------
// 1.1.1
// dj_desc_type_dj_net_endpoint
//   constant: an endpoint: "a TCP endpoint at db.example, with port 443", "a
// Unix socket endpoint at /run/app.sock". Its facts: host, port and
// protocol ("tcp", "udp" or "unix").
extern const struct dj_desc_type dj_desc_type_dj_net_endpoint;

// 1.1.2
// dj_desc_type_dj_net_io_result
//   constant: what a read or a write did: "an I/O result of 512 bytes", "an
// I/O result at the end of the stream", "a failed I/O result, with the error
// connection reset". Its facts: count, error (as d_net_error_string phrases
// it), ok and eof.
extern const struct dj_desc_type dj_desc_type_dj_net_io_result;

// 1.2    URLs
//------------------------------------------------------------------------------
// 1.2.1
// dj_desc_type_dj_net_url
//   constant: a parsed URL: "a URL for db.example, with user app and a
// password", "a relative URL"; its scheme, port, path, query and fragment
// in the sentence. Its facts: scheme, host, host_kind, port, path,
// query_set, query, fragment, user, password_set, password and text, the
// query, password and text as D_CFG_DESC_OF_NET_SECRETS allows.
extern const struct dj_desc_type dj_desc_type_dj_net_url;

// 1.3    Memory
//------------------------------------------------------------------------------
// 1.3.1
// dj_desc_type_dj_net_ring
//   constant: a pipe's byte ring: "a byte ring of 4096 bytes, with 12 bytes
// waiting", "a closed, empty byte ring of 64 bytes". Its facts: capacity,
// size, head, closed, abandoned and storage.
extern const struct dj_desc_type dj_desc_type_dj_net_ring;

#endif  // D_INTERNAL_DESC_OF_NET

#if D_INTERNAL_DESC_OF_NET


//==============================================================================
// 2.  RECORDS
//==============================================================================
// each described type as its describer knows it, as db's are (db_desc.h):
// the type's fields, in its order. Every field of each is read but the
// URL's port_text, which its port stands for, and the ring's storage, of
// which only whether it is set is read.

// dj_net_desc_endpoint_record
//   struct: struct dj_net_endpoint as its describer knows it, the fields it
// reads, in its order.
struct dj_net_desc_endpoint_record
{
    char                 host[D_NET_HOST_MAX + 1];
    dj_net_port          port;
    enum dj_net_protocol protocol;
};

// dj_net_desc_io_result_record
//   struct: struct dj_net_io_result as its describer knows it, the fields it
// reads, in its order.
struct dj_net_desc_io_result_record
{
    size_t            count;
    enum dj_net_error error;
};

// dj_net_desc_url_record
//   struct: struct dj_net_url as its describer knows it, the fields it
// reads, in its order.
struct dj_net_desc_url_record
{
    struct dj_pack_text  text;
    struct dj_pack_text  scheme;
    struct dj_pack_text  userinfo;
    struct dj_pack_text  host;
    struct dj_pack_text  port_text;
    struct dj_pack_text  path;
    struct dj_pack_text  query;
    struct dj_pack_text  fragment;
    dj_net_port          port;
    enum dj_net_url_host host_kind;
    bool                 has_authority;
    bool                 has_userinfo;
    bool                 has_port;
    bool                 has_query;
    bool                 has_fragment;
};

// dj_net_desc_ring_record
//   struct: struct dj_net_ring as its describer knows it, the fields it
// reads, in its order.
struct dj_net_desc_ring_record
{
    unsigned char* data;
    size_t         capacity;
    size_t         head;
    size_t         size;
    bool           closed;
    bool           abandoned;
};

#endif  // D_INTERNAL_DESC_OF_NET


//==============================================================================
// 3.  LAYOUT
//==============================================================================

// D_NET_DESC_ROW
//   macro: the layout row of one field of a described type, by the type's
// tag and its record's.
// A macro, so that it can stand in a static table's initialiser.
#define D_NET_DESC_ROW(type_, record_, field_)                                 \
    D_DESC_OF_LAYOUT_FIELD(type_,                                              \
                           record_,                                            \
                           field_)

/**
 * @brief net's layout rows as the caller is built: each described type's
 *        size, and the offset and width of each field its describer reads,
 *        as recorded and as the type has them.
 *
 * @param[out] _rows  set to the rows, static; null when net's describers
 *                    are not built. May be null.
 * @return the rows' count; 0 when net's describers are not built.
 */
D_INLINE
size_t
d_desc_of_net_layout_here(
    const struct dj_desc_of_layout** _rows
)
{
#if D_INTERNAL_DESC_OF_NET
    static const struct dj_desc_of_layout rows[] =
    {
        D_DESC_OF_LAYOUT_SIZE(dj_net_endpoint,
                              dj_net_desc_endpoint_record),
        D_NET_DESC_ROW(dj_net_endpoint, dj_net_desc_endpoint_record, host),
        D_NET_DESC_ROW(dj_net_endpoint, dj_net_desc_endpoint_record, port),
        D_NET_DESC_ROW(dj_net_endpoint,
                       dj_net_desc_endpoint_record,
                       protocol),
        D_DESC_OF_LAYOUT_SIZE(dj_net_io_result,
                              dj_net_desc_io_result_record),
        D_NET_DESC_ROW(dj_net_io_result,
                       dj_net_desc_io_result_record,
                       count),
        D_NET_DESC_ROW(dj_net_io_result,
                       dj_net_desc_io_result_record,
                       error),
        D_DESC_OF_LAYOUT_SIZE(dj_net_url,
                              dj_net_desc_url_record),
        D_NET_DESC_ROW(dj_net_url, dj_net_desc_url_record, text),
        D_NET_DESC_ROW(dj_net_url, dj_net_desc_url_record, scheme),
        D_NET_DESC_ROW(dj_net_url, dj_net_desc_url_record, userinfo),
        D_NET_DESC_ROW(dj_net_url, dj_net_desc_url_record, host),
        D_NET_DESC_ROW(dj_net_url, dj_net_desc_url_record, port_text),
        D_NET_DESC_ROW(dj_net_url, dj_net_desc_url_record, path),
        D_NET_DESC_ROW(dj_net_url, dj_net_desc_url_record, query),
        D_NET_DESC_ROW(dj_net_url, dj_net_desc_url_record, fragment),
        D_NET_DESC_ROW(dj_net_url, dj_net_desc_url_record, port),
        D_NET_DESC_ROW(dj_net_url, dj_net_desc_url_record, host_kind),
        D_NET_DESC_ROW(dj_net_url, dj_net_desc_url_record, has_authority),
        D_NET_DESC_ROW(dj_net_url, dj_net_desc_url_record, has_userinfo),
        D_NET_DESC_ROW(dj_net_url, dj_net_desc_url_record, has_port),
        D_NET_DESC_ROW(dj_net_url, dj_net_desc_url_record, has_query),
        D_NET_DESC_ROW(dj_net_url, dj_net_desc_url_record, has_fragment),
        D_DESC_OF_LAYOUT_SIZE(dj_net_ring,
                              dj_net_desc_ring_record),
        D_NET_DESC_ROW(dj_net_ring, dj_net_desc_ring_record, data),
        D_NET_DESC_ROW(dj_net_ring, dj_net_desc_ring_record, capacity),
        D_NET_DESC_ROW(dj_net_ring, dj_net_desc_ring_record, head),
        D_NET_DESC_ROW(dj_net_ring, dj_net_desc_ring_record, size),
        D_NET_DESC_ROW(dj_net_ring, dj_net_desc_ring_record, closed),
        D_NET_DESC_ROW(dj_net_ring, dj_net_desc_ring_record, abandoned)
    };

    // the rows, where asked
    if (_rows != NULL)
    {
        *_rows = rows;
    }

    return sizeof(rows) / sizeof(rows[0]);
#else
    // no rows in this build
    if (_rows != NULL)
    {
        *_rows = NULL;
    }

    return 0u;
#endif
}

#undef D_NET_DESC_ROW

/**
 * @brief net's layout rows as the library was built.
 *
 * @param[out] _rows  as d_desc_of_net_layout_here.
 * @return as d_desc_of_net_layout_here.
 */
size_t
d_desc_of_net_layout(
    const struct dj_desc_of_layout** _rows
);

/**
 * @brief Whether the library lays net's described types out as the caller
 *        does, as far as its describers read.
 *
 * @param[out] _index  set to the first row the two differ in; may be null.
 * @return 1 when they agree, or neither has net's describers; else 0.
 */
D_INLINE
int
d_desc_of_net_agrees(
    size_t* _index
)
{
    const struct dj_desc_of_layout* built = NULL;
    const struct dj_desc_of_layout* here  = NULL;
    size_t built_count = d_desc_of_net_layout(&built);
    size_t here_count  = d_desc_of_net_layout_here(&here);

    return d_desc_of_agree(built,
                           built_count,
                           here,
                           here_count,
                           _index);
}

D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_OF_NET_DESC_H
