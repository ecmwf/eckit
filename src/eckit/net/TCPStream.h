// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

// File TCPStream.h
// Baudouin Raoult - ECMWF May 96

#pragma once

#include "eckit/memory/Counted.h"
#include "eckit/net/SocketStreamBase.h"
#include "eckit/net/TCPSocket.h"

namespace eckit::net {

class TCPServer;

//----------------------------------------------------------------------------------------------------------------------

class TCPStreamBase : public SocketStreamBase {
public:

    TCPStreamBase() {}

    in_addr remoteAddr() { return socket().remoteAddr(); }

protected:

    std::string name() const override;


private:  // methods

    std::string nonConstName();
    TCPSocket& socket() override = 0;
};

//----------------------------------------------------------------------------------------------------------------------

class TCPStream : public TCPStreamBase {
public:

    /// @note Takes ownership of TCPSocket;
    TCPStream(net::TCPSocket&);

    ~TCPStream() override;

    TCPSocket& socket() override { return socket_; }

protected:  // members

    TCPSocket socket_;

private:

    TCPStream(TCPServer&);

    void closeOutput() override;
};

//----------------------------------------------------------------------------------------------------------------------


class InstantTCPStream : public TCPStreamBase {
public:

    /// @note  does not take ownership of TCPSocket
    InstantTCPStream(net::TCPSocket& socket) : socket_(socket) {}

    TCPSocket& socket() override { return socket_; }

private:

    InstantTCPStream(TCPServer&);

    TCPSocket& socket_;
};

//----------------------------------------------------------------------------------------------------------------------


class SharedTCPStream : public TCPStream, public Counted {
public:

    SharedTCPStream(net::TCPSocket&);

private:

    ~SharedTCPStream() override;

    SharedTCPStream(TCPServer&);
};

//----------------------------------------------------------------------------------------------------------------------

}  // namespace eckit::net
