// SPDX-FileCopyrightText: 1996- European Centre for Medium-Range Weather Forecasts (ECMWF)
// SPDX-License-Identifier: Apache-2.0

#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

#include <functional>
#include <future>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "eckit/exception/Exceptions.h"
#include "eckit/filesystem/LocalPathName.h"
#include "eckit/io/Buffer.h"
#include "eckit/log/Log.h"
#include "eckit/net/SocketStream.h"
#include "eckit/net/SocketStreamBase.h"
#include "eckit/net/TCPClient.h"
#include "eckit/net/TCPServer.h"
#include "eckit/net/TCPStream.h"
#include "eckit/net/UnixSocketClient.h"
#include "eckit/net/UnixSocketServer.h"
#include "eckit/serialisation/BadTag.h"
#include "eckit/serialisation/ResizableMemoryStream.h"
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
// Streams over any socket
//
// Each test runs over a Unix socket and over a TCP socket. Both ends live in the one thread: a peer's writes wait in
// the socket buffers until they are read. Accepting is bounded by a timeout, and reading by a receive timeout, so that
// a failure is reported rather than hanging the test.

constexpr int timeoutSeconds = 10;

/// Relative to the working directory, as sun_path holds only about 100 characters
LocalPathName socketPath() {
    return LocalPathName("eckit_test_socket_stream." + std::to_string(::getpid()) + ".sock");
}

/// Reading from the socket fails, rather than waits for ever
void boundReads(Socket& socket) {
    timeval timeout{timeoutSeconds, 0};
    ASSERT(::setsockopt(socket.socket(), SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout)) == 0);
}

/// A listening socket, and a way to connect to it
class Transport {
public:

    virtual ~Transport() = default;

    virtual std::unique_ptr<Socket> connect() = 0;
    virtual std::unique_ptr<Socket> accept()  = 0;
};

class UnixTransport : public Transport {
public:

    std::unique_ptr<Socket> connect() override {
        auto client = std::make_unique<UnixSocketClient>();
        client->connect(socketPath());
        return client;
    }

    std::unique_ptr<Socket> accept() override { return server_.acceptSocket("Waiting for connection", timeoutSeconds); }

private:

    UnixSocketServer server_{socketPath()};
};

class TCPTransport : public Transport {
public:

    std::unique_ptr<Socket> connect() override {
        auto client = std::make_unique<TCPClient>();
        client->connect("localhost", server_.localPort());
        return client;
    }

    std::unique_ptr<Socket> accept() override { return server_.acceptSocket("Waiting for connection", timeoutSeconds); }

private:

    EphemeralTCPServer server_;
};

/// Two connected sockets
struct Peers {
    std::unique_ptr<Socket> accepted;
    std::unique_ptr<Socket> client;
};

Peers connect(Transport& transport) {
    Peers peers;
    peers.client   = transport.connect();  // waits in the backlog of the listener until accepted
    peers.accepted = transport.accept();
    boundReads(*peers.client);
    boundReads(*peers.accepted);
    return peers;
}

/// Runs the test over each transport, with a new listener each time
void forEachTransport(const std::function<void(Transport&)>& test) {
    {
        UnixTransport transport;
        test(transport);
    }
    {
        TCPTransport transport;
        test(transport);
    }
}

//----------------------------------------------------------------------------------------------------------------------

CASE("A request and its reply go through a SocketStreamBase over any socket") {
    forEachTransport([](Transport& transport) {
        Peers peers = connect(transport);

        SocketStream serverStream(std::move(peers.accepted));
        InstantSocketStream clientStream(*peers.client);
        SocketStreamBase& server = serverStream;
        SocketStreamBase& client = clientStream;

        client << std::string("ping") << 42;

        std::string request;
        int number = 0;
        server >> request >> number;
        EXPECT_EQUAL(request, "ping");
        EXPECT_EQUAL(number, 42);

        server << std::string("pong");

        std::string reply;
        client >> reply;
        EXPECT_EQUAL(reply, "pong");
    });
}

CASE("A SocketStream needs a socket") {
    EXPECT_THROWS_AS(SocketStream{std::unique_ptr<Socket>()}, AssertionFailed);
}

//----------------------------------------------------------------------------------------------------------------------
// End of file, and short reads

/// The bytes of a value on the wire
std::string serialised(const std::string& value) {
    Buffer buffer(1024);
    ResizableMemoryStream stream(buffer);
    stream << value;
    return std::string(static_cast<const char*>(buffer.data()), stream.position());
}

/// What a reader gets by reading a value: the value, or the kind of failure
std::string outcome(Stream& reader) {
    try {
        std::string value;
        reader >> value;
        return "value " + value;
    }
    catch (const BadTag&) {
        return "BadTag";
    }
    catch (const ReadError&) {
        return "ReadError";
    }
}

/// The writer sends a value and then some bytes (which may be none) of a second one, and closes. The reader reads the
/// first value, and the outcome is of its reading the second.
std::string readSecond(Stream& reader, std::unique_ptr<Socket> writer, const std::string& bytesOfSecond) {
    std::string bytes = serialised("first") + bytesOfSecond;
    ASSERT(writer->write(bytes.data(), bytes.size()) == static_cast<long>(bytes.size()));
    writer.reset();  // closes

    EXPECT_EQUAL(outcome(reader), "value first");
    return outcome(reader);
}

/// The ways for a peer to stop, and what a reader gets
struct Closure {
    std::string description;
    std::string bytesOfSecond;
    std::string expected;
};

std::vector<Closure> closures() {
    const std::string second = serialised("second");
    return {
        {"between two values", "", "BadTag"},
        {"after the tag of a value", second.substr(0, 1), "ReadError"},
        {"in the middle of a value", second.substr(0, second.size() - 3), "ReadError"},
    };
}

CASE("A SocketStream gets BadTag when the peer closes between two values, and ReadError in the middle of one") {
    for (const Closure& closure : closures()) {
        Log::info() << "Peer closes " << closure.description << std::endl;

        forEachTransport([&closure](Transport& transport) {
            Peers peers = connect(transport);
            SocketStream reader(std::move(peers.accepted));
            EXPECT_EQUAL(readSecond(reader, std::move(peers.client), closure.bytesOfSecond), closure.expected);
        });
    }
}

CASE("An InstantSocketStream gets the same as a SocketStream at the end of file and on short reads") {
    for (const Closure& closure : closures()) {
        Log::info() << "Peer closes " << closure.description << std::endl;

        forEachTransport([&closure](Transport& transport) {
            Peers peers = connect(transport);
            InstantSocketStream reader(*peers.accepted);
            EXPECT_EQUAL(readSecond(reader, std::move(peers.client), closure.bytesOfSecond), closure.expected);
        });
    }
}

CASE("A TCPStream gets the same as a SocketStream at the end of file and on short reads") {
    for (const Closure& closure : closures()) {
        Log::info() << "Peer closes " << closure.description << std::endl;

        TCPTransport transport;
        Peers peers = connect(transport);

        // Takes the socket of the accepted peer
        TCPStream reader(dynamic_cast<TCPSocket&>(*peers.accepted));
        EXPECT_EQUAL(readSecond(reader, std::move(peers.client), closure.bytesOfSecond), closure.expected);
    }
}

//----------------------------------------------------------------------------------------------------------------------
// Ownership

CASE("Destroying a SocketStream closes its socket, which the peer sees as end of file") {
    forEachTransport([](Transport& transport) {
        Peers peers = connect(transport);
        InstantSocketStream client(*peers.client);

        {
            SocketStream server(std::move(peers.accepted));
            server << std::string("goodbye");
        }

        std::string message;
        client >> message;
        EXPECT_EQUAL(message, "goodbye");

        char buf;
        EXPECT_EQUAL(client.read(&buf, 1), 0);
    });
}

CASE("Destroying an InstantSocketStream leaves its socket open, and usable") {
    forEachTransport([](Transport& transport) {
        Peers peers = connect(transport);
        InstantSocketStream server(*peers.accepted);

        {
            InstantSocketStream client(*peers.client);
            client << std::string("ping");
        }

        EXPECT(peers.client->isConnected());

        std::string request;
        server >> request;
        EXPECT_EQUAL(request, "ping");

        // A further request and reply, on a new stream
        {
            InstantSocketStream client(*peers.client);
            client << std::string("again");

            server >> request;
            EXPECT_EQUAL(request, "again");
            server << std::string("pong");

            std::string reply;
            client >> reply;
            EXPECT_EQUAL(reply, "pong");
        }
    });
}

//----------------------------------------------------------------------------------------------------------------------
// Closing the output

CASE("Closing the output of a SocketStream shuts down its socket, which the peer sees as end of file") {
    forEachTransport([](Transport& transport) {
        Peers peers = connect(transport);

        SocketStream client(std::move(peers.client));
        InstantSocketStream server(*peers.accepted);

        client << std::string("request");

        // closeOutput() is private in SocketStream, but is part of the public interface of Stream
        Stream& base = client;
        base.closeOutput();

        std::string request;
        server >> request;
        EXPECT_EQUAL(request, "request");

        char buf;
        EXPECT_EQUAL(server.read(&buf, 1), 0);

        // The input is still open
        server << std::string("reply");

        std::string reply;
        client >> reply;
        EXPECT_EQUAL(reply, "reply");
    });
}

CASE("Closing the output of an InstantSocketStream is not implemented, and leaves the socket usable") {
    forEachTransport([](Transport& transport) {
        Peers peers = connect(transport);

        SocketStream server(std::move(peers.accepted));
        InstantSocketStream client(*peers.client);

        Stream& base = client;
        EXPECT_THROWS_AS(base.closeOutput(), NotImplemented);

        EXPECT(peers.client->isConnected());

        client << std::string("request");

        std::string request;
        server >> request;
        EXPECT_EQUAL(request, "request");
        server << std::string("reply");

        std::string reply;
        client >> reply;
        EXPECT_EQUAL(reply, "reply");
    });
}

//----------------------------------------------------------------------------------------------------------------------

}  // namespace

int main(int argc, char** argv) {
    int result = eckit::testing::run_tests(argc, argv);
    ::unlink((socketPath() + ".lock").localPath());  // Servers never remove their lock files
    return result;
}
