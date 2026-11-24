// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

#include "eckit/net/SocketStreamBase.h"

#include <sstream>

namespace eckit::net {

//----------------------------------------------------------------------------------------------------------------------

long SocketStreamBase::write(const void* buf, long len) {
    return socket().write(buf, len);
}

long SocketStreamBase::read(void* buf, long len) {
    return socket().read(buf, len);
}

std::string SocketStreamBase::name() const {
    // socket() is not const, and Stream::name() is (a 'mutable' solution is not available)
    std::ostringstream r;
    r << "SocketStream[" << const_cast<SocketStreamBase*>(this)->socket() << "]";
    return r.str();
}

//----------------------------------------------------------------------------------------------------------------------

}  // namespace eckit::net
