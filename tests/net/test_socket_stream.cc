// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

#include <future>
#include <sstream>
#include <string>

#include "eckit/exception/Exceptions.h"
#include "eckit/net/SocketStreamBase.h"
#include "eckit/net/TCPClient.h"
#include "eckit/net/TCPServer.h"
#include "eckit/net/TCPStream.h"
#include "eckit/testing/Test.h"

using namespace eckit;
using namespace eckit::net;

namespace {

//----------------------------------------------------------------------------------------------------------------------

/// Exposes the protected name() of the stream
class NamedTCPStream : public TCPStream {
public:

    using TCPStream::name;
    using TCPStream::TCPStream;
};

//----------------------------------------------------------------------------------------------------------------------

CASE("A TCPStream carries a request and its reply through a SocketStreamBase") {
    EphemeralTCPServer server;
    int port = server.localPort();

    auto peer = std::async(std::launch::async, [&server] {
        TCPStream stream(server.accept());
        SocketStreamBase& base = stream;

        std::string request;
        base >> request;
        EXPECT_EQUAL(request, "ping");
        base << std::string("pong");
    });

    TCPClient client;
    client.connect("localhost", port);

    TCPStream stream(client);
    SocketStreamBase& base = stream;

    base << std::string("ping");

    std::string reply;
    base >> reply;
    EXPECT_EQUAL(reply, "pong");

    peer.get();
}

CASE("Closing the output of a TCPStream shuts down its socket, which the peer sees as end of file") {
    EphemeralTCPServer server;
    int port = server.localPort();

    auto peer = std::async(std::launch::async, [&server] {
        TCPStream stream(server.accept());

        std::string request;
        stream >> request;
        EXPECT_EQUAL(request, "request");

        char buf;
        EXPECT_EQUAL(stream.read(&buf, 1), 0);

        stream << std::string("reply");
    });

    TCPClient client;
    client.connect("localhost", port);

    TCPStream stream(client);
    stream << std::string("request");

    // closeOutput() is private in TCPStream, but is part of the public interface of Stream
    Stream& base = stream;
    base.closeOutput();

    std::string reply;
    stream >> reply;
    EXPECT_EQUAL(reply, "reply");

    peer.get();
}

CASE("Closing the output of an InstantTCPStream is not implemented") {
    EphemeralTCPServer server;
    int port = server.localPort();

    auto peer = std::async(std::launch::async, [&server] {
        TCPStream stream(server.accept());

        std::string request;
        stream >> request;
        EXPECT_EQUAL(request, "request");
    });

    TCPClient client;
    client.connect("localhost", port);

    InstantTCPStream stream(client);
    stream << std::string("request");
    EXPECT_THROWS_AS(stream.closeOutput(), NotImplemented);

    // The socket is untouched
    EXPECT(client.isConnected());

    peer.get();
}

CASE("The name of a TCP stream is still that of a TCPStream") {
    EphemeralTCPServer server;
    int port = server.localPort();

    auto peer = std::async(std::launch::async, [&server] { server.accept(); });

    TCPClient client;
    client.connect("localhost", port);
    peer.get();

    NamedTCPStream stream(client);

    EXPECT_EQUAL(stream.name().rfind("TCPStream[", 0), 0u);

    std::ostringstream printed;
    printed << stream;
    EXPECT_EQUAL(printed.str(), stream.name());
}

//----------------------------------------------------------------------------------------------------------------------

}  // namespace

int main(int argc, char** argv) {
    return eckit::testing::run_tests(argc, argv);
}
