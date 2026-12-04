#pragma once

#include "Network/NetworkEventQueue.h"
#include "Network/NetworkTypes.h"
#include "Network/PacketCodec.h"
#include "Network/TcpSocket.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>


// Owns the network worker and exposes events for the game main thread.
class NetworkManager
{
public:
    explicit NetworkManager(
        std::size_t maxPacketSize = PacketCodec::DefaultMaxPacketSize
    );
    ~NetworkManager();

    NetworkManager(const NetworkManager&) = delete;
    NetworkManager& operator=(const NetworkManager&) = delete;

    bool startHost(std::uint16_t port, int backlog = 1);
    bool connectToHost(
        const std::string& ipv4Address,
        std::uint16_t port,
        int timeoutMilliseconds = 5000
    );

    bool sendPayload(const std::string& payload);
    bool pollEvent(NetworkEvent& event);
    ConnectionState getState() const;
    void stop();

private:
    void hostWorker(std::uint16_t port, int backlog);
    void clientWorker(
        std::string ipv4Address,
        std::uint16_t port,
        int timeoutMilliseconds
    );
    void receiveLoop();
    void publishError(const std::string& message);
    void closeConnection();

    const std::size_t maxPacketSize;
    std::atomic<ConnectionState> state{ConnectionState::Disconnected};
    std::atomic<bool> stopRequested{false};
    std::thread worker;
    std::mutex lifecycleMutex;
    std::mutex connectionMutex;
    TcpSocket connection;
    NetworkEventQueue events;
};
