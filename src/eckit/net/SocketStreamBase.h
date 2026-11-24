// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

/// @date Nov 2026
/// @author Simon Smart

#pragma once

#include <string>

#include "eckit/net/Socket.h"
#include "eckit/serialisation/Stream.h"

namespace eckit::net {

//----------------------------------------------------------------------------------------------------------------------

/// @note Some derided classes own/close their socket. Others do no. This is up to
/// the needs of the derived class

class SocketStreamBase : public Stream {
public:  // methods

    long write(const void* buf, long len) override;

    long read(void* buf, long len) override;

protected:  // methods

    SocketStreamBase() = default;

    std::string name() const override;

private:  // methods

    virtual Socket& socket() = 0;
};

//----------------------------------------------------------------------------------------------------------------------

}  // namespace eckit::net
