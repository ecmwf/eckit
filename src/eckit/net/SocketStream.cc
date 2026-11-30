// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

#include "eckit/net/SocketStream.h"

#include <utility>

#include "eckit/exception/Exceptions.h"

namespace eckit::net {

//----------------------------------------------------------------------------------------------------------------------

SocketStream::SocketStream(std::unique_ptr<Socket> socket) : socket_(std::move(socket)) {
    ASSERT(socket_);
}

SocketStream::~SocketStream() = default;

void SocketStream::closeOutput() {
    socket_->closeOutput();
}

//----------------------------------------------------------------------------------------------------------------------

}  // namespace eckit::net
