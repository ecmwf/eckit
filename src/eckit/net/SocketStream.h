// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

/// @date Nov 2026
/// @author Simon Smart

#pragma once

#include <memory>

#include "eckit/net/Socket.h"
#include "eckit/net/SocketStreamBase.h"

namespace eckit::net {

//----------------------------------------------------------------------------------------------------------------------

class SocketStream : public SocketStreamBase {
public:  // methods

    /// @note Takes ownership of the socket. Must not be null
    explicit SocketStream(std::unique_ptr<Socket> socket);

    ~SocketStream() override;

private:  // methods

    Socket& socket() override { return *socket_; }

    /// Shuts down the output of the socket, which the peer sees as end-of-file
    void closeOutput() override;

private:  // members

    std::unique_ptr<Socket> socket_;
};

//----------------------------------------------------------------------------------------------------------------------

class InstantSocketStream : public SocketStreamBase {
public:  // methods

    /// @note Does not take ownership of the socket
    explicit InstantSocketStream(Socket& socket) : socket_(socket) {}

private:  // methods

    Socket& socket() override { return socket_; }

private:  // members

    Socket& socket_;
};

//----------------------------------------------------------------------------------------------------------------------

}  // namespace eckit::net
