/*******************************************************************************
* djinterp [net]                                                  net_common.cpp
*
* The out-of-line members of net_common.hpp: the C++ connection interface's
* destructor, so its vtable has one home, and the two bridges to C -
* DCConnection's operations and DCConnectionAdapter's thunks and table.
*   Everything else in net_common.hpp is inline or a template, and stays
* there.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/modules/net/cpp/net_common.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.16
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/net/cpp/net_common.hpp"  // corresponding header
// std
#include <cstddef>  // std::size_t


NS_DJINTERP
NS_NET

/*
DConnection::~DConnection
  The interface's one out-of-line member, so its vtable has one home, here.
*/
DConnection::
~DConnection()
{}

/*
DCConnection::~DCConnection
  Destroys the owned C connection; a moved-from one holds none, which
d_net_connection_destroy ignores.
*/
DCConnection::
~DCConnection()
{
    ::d_net_connection_destroy(m_connection);
}

/*
DCConnection::read
  Forwards to net_common.h's dispatch and converts the result.
*/
DIoResult
DCConnection::read(
    void*       _buffer,
    std::size_t _size
)
{
    return from_c(::d_net_connection_read(m_connection,
                                          _buffer,
                                          _size));
}

/*
DCConnection::write
  Forwards to net_common.h's dispatch and converts the result.
*/
DIoResult
DCConnection::write(
    const void* _data,
    std::size_t _size
)
{
    return from_c(::d_net_connection_write(m_connection,
                                           _data,
                                           _size));
}

/*
DCConnection::is_open
  Forwards to net_common.h's dispatch.
*/
bool
DCConnection::is_open() const
{
    return ::d_net_connection_is_open(m_connection);
}

/*
DCConnection::close
  Forwards to net_common.h's dispatch.
*/
void
DCConnection::close()
{
    ::d_net_connection_close(m_connection);

    return;
}

/*
DCConnection::shutdown
  Converts the mode, forwards, and converts the error back.
*/
DIoError::value
DCConnection::shutdown(
    DShutdownMode::value _mode
)
{
    return from_c(::d_net_connection_shutdown(m_connection,
                                              to_c(_mode)));
}

/*
DCConnection::remote_endpoint
  An address the C connection cannot give is the empty endpoint.
*/
DEndpoint
DCConnection::remote_endpoint() const
{
    dj_net_endpoint address = {};

    // an unknown address is the empty endpoint
    if (!::d_net_connection_remote_endpoint(m_connection,
                                            &address))
    {
        return DEndpoint();
    }

    return from_c(address);
}

/*
DCConnection::local_endpoint
  An address the C connection cannot give is the empty endpoint.
*/
DEndpoint
DCConnection::local_endpoint() const
{
    dj_net_endpoint address = {};

    // an unknown address is the empty endpoint
    if (!::d_net_connection_local_endpoint(m_connection,
                                           &address))
    {
        return DEndpoint();
    }

    return from_c(address);
}

/*
DCConnectionAdapter::m_export
  Stores a known address; an empty host means unknown.
*/
bool
DCConnectionAdapter::m_export(
    const DEndpoint& _address,
    dj_net_endpoint* _out
) D_NOEXCEPT
{
    return ( (!_address.host.empty()) &&
             (to_c(_address,
                   *_out) == DIoError::none) );
}

/*
DCConnectionAdapter::m_read
  Each thunk finds its adapter from the C connection, the adapter's first
member, and forwards to the borrowed C++ connection.
*/
dj_net_io_result
DCConnectionAdapter::m_read(
    dj_net_connection* _connection,
    void*              _buffer,
    std::size_t        _size
) D_NOEXCEPT
{
    return to_c(m_of(_connection).m_target->read(_buffer,
                                                 _size));
}

/*
DCConnectionAdapter::m_write
  As m_read.
*/
dj_net_io_result
DCConnectionAdapter::m_write(
    dj_net_connection* _connection,
    const void*        _data,
    std::size_t        _size
) D_NOEXCEPT
{
    return to_c(m_of(_connection).m_target->write(_data,
                                                  _size));
}

/*
DCConnectionAdapter::m_is_open
  As m_read.
*/
bool
DCConnectionAdapter::m_is_open(
    const dj_net_connection* _connection
) D_NOEXCEPT
{
    return m_of(_connection).m_target->is_open();
}

/*
DCConnectionAdapter::m_close
  As m_read.
*/
void
DCConnectionAdapter::m_close(
    dj_net_connection* _connection
) D_NOEXCEPT
{
    m_of(_connection).m_target->close();

    return;
}

/*
DCConnectionAdapter::m_shutdown
  As m_read, converting the mode one way and the error the other.
*/
dj_net_error
DCConnectionAdapter::m_shutdown(
    dj_net_connection* _connection,
    dj_net_shutdown    _mode
) D_NOEXCEPT
{
    return to_c(m_of(_connection).m_target->shutdown(from_c(_mode)));
}

/*
DCConnectionAdapter::m_remote_endpoint
  As m_read, exporting the address through m_export.
*/
bool
DCConnectionAdapter::m_remote_endpoint(
    const dj_net_connection* _connection,
    dj_net_endpoint*         _out
) D_NOEXCEPT
{
    return m_export(m_of(_connection).m_target->remote_endpoint(),
                    _out);
}

/*
DCConnectionAdapter::m_local_endpoint
  As m_read, exporting the address through m_export.
*/
bool
DCConnectionAdapter::m_local_endpoint(
    const dj_net_connection* _connection,
    dj_net_endpoint*         _out
) D_NOEXCEPT
{
    return m_export(m_of(_connection).m_target->local_endpoint(),
                    _out);
}

/*
DCConnectionAdapter::m_vtable
  The one table every adapter points at: no destroy, since the adapter's
storage belongs to its owner, and no available, since a C++ connection
cannot say how much is waiting.
*/
const dj_net_connection_vtable&
DCConnectionAdapter::m_vtable() D_NOEXCEPT
{
    static const dj_net_connection_vtable table =
    {
        &DCConnectionAdapter::m_read,
        &DCConnectionAdapter::m_write,
        &DCConnectionAdapter::m_is_open,
        &DCConnectionAdapter::m_close,
        &DCConnectionAdapter::m_shutdown,
        &DCConnectionAdapter::m_remote_endpoint,
        &DCConnectionAdapter::m_local_endpoint,
        D_NULLPTR,
        D_NULLPTR
    };

    return table;
}

NS_END  // net
NS_END  // djinterp
