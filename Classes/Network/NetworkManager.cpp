#include "Network/NetworkManager.h"

#include <array>
#include <exception>
#include <utility>
#include <vector>


NetworkManager::NetworkManager(std::size_t maxPacketSize)
    : maxPacketSize(maxPacketSize)
{
    // Validate the configured limit before a worker is started.
    PacketCodec validator(maxPacketSize);
}

NetworkManager::~NetworkManager()
{
    stop();
}

bool NetworkManager::startHost(std::uint16_t port, int backlog)
{
    stop();
    events.clear();

    if (backlog <= 0)
    {
        publishError("Listen backlog must be positive");
        return false;
    }

    std::lock_guard<std::mutex> lock(lifecycleMutex);
    stopRequested.store(false);
    state.store(ConnectionState::Connecting);

    try
    {
        worker = std::thread(&NetworkManager::hostWorker, this, port, backlog);
    }
    catch (const std::exception& exception)
    {
        state.store(ConnectionState::Disconnected);
        publishError(std::string("Failed to start host worker: ") + exception.what());
        return false;
    }

    return true;
}

bool NetworkManager::connectToHost(
    const std::string& ipv4Address,
    std::uint16_t port,
    int timeoutMilliseconds
)
{
    stop();
    events.clear();

    if (ipv4Address.empty() || port == 0 || timeoutMilliseconds < 0)
    {
        publishError("IPv4 address, port, or timeout is invalid");
        return false;
    }

    std::lock_guard<std::mutex> lock(lifecycleMutex);
    stopRequested.store(false);
    state.store(ConnectionState::Connecting);

    try
    {
        worker = std::thread(
            &NetworkManager::clientWorker,
            this,
            ipv4Address,
            port,
            timeoutMilliseconds
        );
    }
    catch (const std::exception& exception)
    {
        state.store(ConnectionState::Disconnected);
        publishError(std::string("Failed to start client worker: ") + exception.what());
        return false;
    }

    return true;
}

bool NetworkManager::sendPayload(const std::string& payload)
{
    if (state.load() != ConnectionState::Connected)
    {
        publishError("Cannot send while disconnected");
        return false;
    }

    PacketCodec codec(maxPacketSize);
    PacketCodec::ByteBuffer packet;
    try
    {
        packet = codec.encode(payload);
    }
    catch (const std::exception& exception)
    {
        publishError(exception.what());
        return false;
    }

    std::string error;
    std::lock_guard<std::mutex> lock(connectionMutex);
    if (!connection.sendAll(packet.data(), packet.size(), error))
    {
        publishError(error);
        return false;
    }

    return true;
}

bool NetworkManager::pollEvent(NetworkEvent& event)
{
    return events.tryPop(event);
}

ConnectionState NetworkManager::getState() const
{
    return state.load();
}

void NetworkManager::stop()
{
    std::unique_lock<std::mutex> lock(lifecycleMutex);
    stopRequested.store(true);

    if (worker.joinable())
    {
        state.store(ConnectionState::Closing);
        lock.unlock();
        worker.join();
        lock.lock();
    }

    closeConnection();
    state.store(ConnectionState::Disconnected);
}

void NetworkManager::hostWorker(std::uint16_t port, int backlog)
{
    TcpSocket listener;
    std::string error;
    if (!listener.bindAndListen(port, backlog, error))
    {
        publishError(error);
        state.store(ConnectionState::Disconnected);
        return;
    }

    const std::uint16_t listeningPort = listener.getLocalPort(error);
    if (listeningPort == 0)
    {
        publishError(error);
        state.store(ConnectionState::Disconnected);
        return;
    }
    events.push({
        NetworkEventType::Listening,
        std::to_string(listeningPort),
        0,
        "Listening on 0.0.0.0"
    });

    while (!stopRequested.load())
    {
        bool readable = false;
        if (!listener.waitUntilReadable(100, readable, error))
        {
            publishError(error);
            state.store(ConnectionState::Disconnected);
            return;
        }
        if (!readable)
        {
            continue;
        }

        std::string peerAddress;
        std::uint16_t peerPort = 0;
        TcpSocket accepted = listener.accept(peerAddress, peerPort, error);
        if (!accepted.isValid())
        {
            publishError(error);
            state.store(ConnectionState::Disconnected);
            return;
        }

        {
            std::lock_guard<std::mutex> lock(connectionMutex);
            connection = std::move(accepted);
        }
        state.store(ConnectionState::Connected);
        events.push({
            NetworkEventType::Connected,
            peerAddress,
            0,
            "Client connected from port " + std::to_string(peerPort)
        });
        receiveLoop();
        return;
    }

    state.store(ConnectionState::Disconnected);
}

void NetworkManager::clientWorker(
    std::string ipv4Address,
    std::uint16_t port,
    int timeoutMilliseconds
)
{
    TcpSocket connectedSocket;
    std::string error;
    if (!connectedSocket.connect(ipv4Address, port, error, timeoutMilliseconds))
    {
        publishError(error);
        state.store(ConnectionState::Disconnected);
        return;
    }

    if (stopRequested.load())
    {
        state.store(ConnectionState::Disconnected);
        return;
    }

    {
        std::lock_guard<std::mutex> lock(connectionMutex);
        connection = std::move(connectedSocket);
    }
    state.store(ConnectionState::Connected);
    events.push({NetworkEventType::Connected, ipv4Address, 0, "Connected to host"});
    receiveLoop();
}

void NetworkManager::receiveLoop()
{
    PacketCodec codec(maxPacketSize);
    std::array<std::uint8_t, 4096> buffer{};

    while (!stopRequested.load())
    {
        bool readable = false;
        std::string error;
        int received = -1;

        {
            std::lock_guard<std::mutex> lock(connectionMutex);
            if (!connection.waitUntilReadable(100, readable, error))
            {
                if (!stopRequested.load())
                {
                    publishError(error);
                }
                break;
            }
            if (readable)
            {
                received = connection.receive(buffer.data(), buffer.size(), error);
            }
        }

        if (!readable)
        {
            continue;
        }
        if (received == 0)
        {
            events.push({
                NetworkEventType::Disconnected,
                "",
                0,
                "Peer closed the connection"
            });
            break;
        }
        if (received < 0)
        {
            if (!stopRequested.load())
            {
                publishError(error);
            }
            break;
        }

        std::vector<std::string> packets;
        if (!codec.append(buffer.data(), static_cast<std::size_t>(received), packets))
        {
            publishError(codec.getLastError());
            break;
        }

        for (std::string& packet : packets)
        {
            events.push({
                NetworkEventType::PacketReceived,
                std::move(packet),
                0,
                ""
            });
        }
    }

    closeConnection();
    state.store(ConnectionState::Disconnected);
}

void NetworkManager::publishError(const std::string& message)
{
    events.push({NetworkEventType::Error, "", 0, message});
}

void NetworkManager::closeConnection()
{
    std::lock_guard<std::mutex> lock(connectionMutex);
    connection.shutdown();
    connection.close();
}
