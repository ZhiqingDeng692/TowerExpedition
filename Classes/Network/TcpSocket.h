#pragma once

#include <cstddef>
#include <cstdint>
#include <string>


// Move-only RAII wrapper for one TCP socket.
class TcpSocket
{
public:
    TcpSocket();
    ~TcpSocket();

    TcpSocket(const TcpSocket&) = delete;
    TcpSocket& operator=(const TcpSocket&) = delete;

    TcpSocket(TcpSocket&& other) noexcept;
    TcpSocket& operator=(TcpSocket&& other) noexcept;

    bool create(std::string& error);
    bool bindAndListen(
        std::uint16_t port,
        int backlog,
        std::string& error
    );
    bool connect(
        const std::string& ipv4Address,
        std::uint16_t port,
        std::string& error,
        int timeoutMilliseconds = 5000
    );

    TcpSocket accept(
        std::string& peerAddress,
        std::uint16_t& peerPort,
        std::string& error
    );

    bool sendAll(
        const std::uint8_t* data,
        std::size_t length,
        std::string& error
    );

    // Returns received byte count, 0 when the peer closes, or -1 on error.
    int receive(
        std::uint8_t* buffer,
        std::size_t capacity,
        std::string& error
    );

    bool waitUntilReadable(
        int timeoutMilliseconds,
        bool& readable,
        std::string& error
    ) const;

    std::uint16_t getLocalPort(std::string& error) const;
    bool isValid() const;
    void shutdown();
    void close();

private:
    static constexpr std::uintptr_t InvalidHandle =
        static_cast<std::uintptr_t>(-1);

    explicit TcpSocket(std::uintptr_t handle);

    std::uintptr_t handle;
};
