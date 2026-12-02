#include "Network/TcpSocket.h"

#include <algorithm>
#include <limits>
#include <utility>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <WinSock2.h>
#include <WS2tcpip.h>
#endif


namespace
{
#ifdef _WIN32
class WinsockRuntime
{
public:
    WinsockRuntime()
    {
        WSADATA data{};
        startupResult = WSAStartup(MAKEWORD(2, 2), &data);
    }

    ~WinsockRuntime()
    {
        if (startupResult == 0)
        {
            WSACleanup();
        }
    }

    int getStartupResult() const
    {
        return startupResult;
    }

private:
    int startupResult = WSASYSNOTREADY;
};

WinsockRuntime& getWinsockRuntime()
{
    static WinsockRuntime runtime;
    return runtime;
}

SOCKET toNativeSocket(std::uintptr_t handle)
{
    return static_cast<SOCKET>(handle);
}

std::string makeSocketError(const std::string& operation, int code)
{
    return operation + " failed with WinSock error " + std::to_string(code);
}
#else
std::string unsupportedError()
{
    return "TcpSocket currently supports only Win32";
}
#endif
}

TcpSocket::TcpSocket()
    : handle(InvalidHandle)
{
}

TcpSocket::TcpSocket(std::uintptr_t handle)
    : handle(handle)
{
}

TcpSocket::~TcpSocket()
{
    close();
}

TcpSocket::TcpSocket(TcpSocket&& other) noexcept
    : handle(std::exchange(other.handle, InvalidHandle))
{
}

TcpSocket& TcpSocket::operator=(TcpSocket&& other) noexcept
{
    if (this != &other)
    {
        close();
        handle = std::exchange(other.handle, InvalidHandle);
    }
    return *this;
}

bool TcpSocket::create(std::string& error)
{
    close();
    error.clear();

#ifdef _WIN32
    const int startupResult = getWinsockRuntime().getStartupResult();
    if (startupResult != 0)
    {
        error = makeSocketError("WSAStartup", startupResult);
        return false;
    }

    const SOCKET socketHandle = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (socketHandle == INVALID_SOCKET)
    {
        error = makeSocketError("socket", WSAGetLastError());
        return false;
    }

    handle = static_cast<std::uintptr_t>(socketHandle);
    return true;
#else
    error = unsupportedError();
    return false;
#endif
}

bool TcpSocket::bindAndListen(
    std::uint16_t port,
    int backlog,
    std::string& error
)
{
    error.clear();

#ifdef _WIN32
    if (!isValid() && !create(error))
    {
        return false;
    }

    const SOCKET socketHandle = toNativeSocket(handle);
    const BOOL reuseAddress = TRUE;
    if (setsockopt(
            socketHandle,
            SOL_SOCKET,
            SO_REUSEADDR,
            reinterpret_cast<const char*>(&reuseAddress),
            sizeof(reuseAddress)
        ) == SOCKET_ERROR)
    {
        error = makeSocketError("setsockopt", WSAGetLastError());
        close();
        return false;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(port);

    if (bind(
            socketHandle,
            reinterpret_cast<const sockaddr*>(&address),
            sizeof(address)
        ) == SOCKET_ERROR)
    {
        error = makeSocketError("bind", WSAGetLastError());
        close();
        return false;
    }

    if (listen(socketHandle, backlog) == SOCKET_ERROR)
    {
        error = makeSocketError("listen", WSAGetLastError());
        close();
        return false;
    }

    return true;
#else
    error = unsupportedError();
    return false;
#endif
}

bool TcpSocket::connect(
    const std::string& ipv4Address,
    std::uint16_t port,
    std::string& error,
    int timeoutMilliseconds
)
{
    error.clear();

#ifdef _WIN32
    if (!isValid() && !create(error))
    {
        return false;
    }
    if (timeoutMilliseconds < 0)
    {
        error = "Connect timeout must not be negative";
        close();
        return false;
    }

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(port);

    const int parseResult = inet_pton(AF_INET, ipv4Address.c_str(), &address.sin_addr);
    if (parseResult != 1)
    {
        error = "Invalid IPv4 address: " + ipv4Address;
        close();
        return false;
    }

    const SOCKET socketHandle = toNativeSocket(handle);
    u_long nonBlocking = 1;
    if (ioctlsocket(socketHandle, FIONBIO, &nonBlocking) == SOCKET_ERROR)
    {
        error = makeSocketError("ioctlsocket", WSAGetLastError());
        close();
        return false;
    }

    const int connectResult = ::connect(
        socketHandle,
        reinterpret_cast<const sockaddr*>(&address),
        sizeof(address)
    );

    if (connectResult == SOCKET_ERROR)
    {
        const int connectError = WSAGetLastError();
        if (connectError != WSAEWOULDBLOCK &&
            connectError != WSAEINPROGRESS &&
            connectError != WSAEALREADY)
        {
            error = makeSocketError("connect", connectError);
            close();
            return false;
        }

        fd_set writeSet;
        fd_set errorSet;
        FD_ZERO(&writeSet);
        FD_ZERO(&errorSet);
        FD_SET(socketHandle, &writeSet);
        FD_SET(socketHandle, &errorSet);

        timeval timeout{};
        timeout.tv_sec = timeoutMilliseconds / 1000;
        timeout.tv_usec = (timeoutMilliseconds % 1000) * 1000;

        const int selectResult = select(
            0,
            nullptr,
            &writeSet,
            &errorSet,
            &timeout
        );
        if (selectResult == SOCKET_ERROR)
        {
            error = makeSocketError("select", WSAGetLastError());
            close();
            return false;
        }
        if (selectResult == 0)
        {
            error = "connect timed out";
            close();
            return false;
        }

        int socketError = 0;
        int optionLength = sizeof(socketError);
        if (getsockopt(
                socketHandle,
                SOL_SOCKET,
                SO_ERROR,
                reinterpret_cast<char*>(&socketError),
                &optionLength
            ) == SOCKET_ERROR)
        {
            error = makeSocketError("getsockopt", WSAGetLastError());
            close();
            return false;
        }
        if (socketError != 0)
        {
            error = makeSocketError("connect", socketError);
            close();
            return false;
        }
    }

    nonBlocking = 0;
    if (ioctlsocket(socketHandle, FIONBIO, &nonBlocking) == SOCKET_ERROR)
    {
        error = makeSocketError("ioctlsocket", WSAGetLastError());
        close();
        return false;
    }

    return true;
#else
    error = unsupportedError();
    return false;
#endif
}

TcpSocket TcpSocket::accept(
    std::string& peerAddress,
    std::uint16_t& peerPort,
    std::string& error
)
{
    peerAddress.clear();
    peerPort = 0;
    error.clear();

#ifdef _WIN32
    if (!isValid())
    {
        error = "Cannot accept on an invalid socket";
        return TcpSocket();
    }

    sockaddr_in address{};
    int addressLength = sizeof(address);
    const SOCKET accepted = ::accept(
        toNativeSocket(handle),
        reinterpret_cast<sockaddr*>(&address),
        &addressLength
    );

    if (accepted == INVALID_SOCKET)
    {
        error = makeSocketError("accept", WSAGetLastError());
        return TcpSocket();
    }

    char addressBuffer[INET_ADDRSTRLEN]{};
    if (inet_ntop(
            AF_INET,
            &address.sin_addr,
            addressBuffer,
            sizeof(addressBuffer)
        ) != nullptr)
    {
        peerAddress = addressBuffer;
    }
    peerPort = ntohs(address.sin_port);

    return TcpSocket(static_cast<std::uintptr_t>(accepted));
#else
    error = unsupportedError();
    return TcpSocket();
#endif
}

bool TcpSocket::sendAll(
    const std::uint8_t* data,
    std::size_t length,
    std::string& error
)
{
    error.clear();

    if (!isValid())
    {
        error = "Cannot send on an invalid socket";
        return false;
    }
    if (length > 0 && data == nullptr)
    {
        error = "Cannot send from a null data pointer";
        return false;
    }

#ifdef _WIN32
    std::size_t sentTotal = 0;
    while (sentTotal < length)
    {
        const std::size_t remaining = length - sentTotal;
        const int chunkSize = static_cast<int>(std::min<std::size_t>(
            remaining,
            static_cast<std::size_t>(std::numeric_limits<int>::max())
        ));

        const int sent = send(
            toNativeSocket(handle),
            reinterpret_cast<const char*>(data + sentTotal),
            chunkSize,
            0
        );
        if (sent == SOCKET_ERROR)
        {
            const int code = WSAGetLastError();
            if (code == WSAEINTR)
            {
                continue;
            }
            error = makeSocketError("send", code);
            return false;
        }
        if (sent == 0)
        {
            error = "send returned zero before all bytes were written";
            return false;
        }

        sentTotal += static_cast<std::size_t>(sent);
    }
    return true;
#else
    error = unsupportedError();
    return false;
#endif
}

int TcpSocket::receive(
    std::uint8_t* buffer,
    std::size_t capacity,
    std::string& error
)
{
    error.clear();

    if (!isValid())
    {
        error = "Cannot receive on an invalid socket";
        return -1;
    }
    if (buffer == nullptr || capacity == 0)
    {
        error = "Receive buffer must not be empty";
        return -1;
    }

#ifdef _WIN32
    const int receiveSize = static_cast<int>(std::min<std::size_t>(
        capacity,
        static_cast<std::size_t>(std::numeric_limits<int>::max())
    ));

    while (true)
    {
        const int received = recv(
            toNativeSocket(handle),
            reinterpret_cast<char*>(buffer),
            receiveSize,
            0
        );
        if (received != SOCKET_ERROR)
        {
            return received;
        }

        const int code = WSAGetLastError();
        if (code != WSAEINTR)
        {
            error = makeSocketError("recv", code);
            return -1;
        }
    }
#else
    error = unsupportedError();
    return -1;
#endif
}

bool TcpSocket::waitUntilReadable(
    int timeoutMilliseconds,
    bool& readable,
    std::string& error
) const
{
    readable = false;
    error.clear();

    if (!isValid())
    {
        error = "Cannot wait on an invalid socket";
        return false;
    }
    if (timeoutMilliseconds < 0)
    {
        error = "Wait timeout must not be negative";
        return false;
    }

#ifdef _WIN32
    const SOCKET socketHandle = toNativeSocket(handle);
    fd_set readSet;
    FD_ZERO(&readSet);
    FD_SET(socketHandle, &readSet);

    timeval timeout{};
    timeout.tv_sec = timeoutMilliseconds / 1000;
    timeout.tv_usec = (timeoutMilliseconds % 1000) * 1000;

    const int result = select(0, &readSet, nullptr, nullptr, &timeout);
    if (result == SOCKET_ERROR)
    {
        error = makeSocketError("select", WSAGetLastError());
        return false;
    }

    readable = result > 0 && FD_ISSET(socketHandle, &readSet);
    return true;
#else
    error = unsupportedError();
    return false;
#endif
}

std::uint16_t TcpSocket::getLocalPort(std::string& error) const
{
    error.clear();

#ifdef _WIN32
    if (!isValid())
    {
        error = "Cannot query an invalid socket";
        return 0;
    }

    sockaddr_in address{};
    int addressLength = sizeof(address);
    if (getsockname(
            toNativeSocket(handle),
            reinterpret_cast<sockaddr*>(&address),
            &addressLength
        ) == SOCKET_ERROR)
    {
        error = makeSocketError("getsockname", WSAGetLastError());
        return 0;
    }

    return ntohs(address.sin_port);
#else
    error = unsupportedError();
    return 0;
#endif
}

bool TcpSocket::isValid() const
{
    return handle != InvalidHandle;
}

void TcpSocket::shutdown()
{
#ifdef _WIN32
    if (isValid())
    {
        ::shutdown(toNativeSocket(handle), SD_BOTH);
    }
#endif
}

void TcpSocket::close()
{
#ifdef _WIN32
    if (isValid())
    {
        closesocket(toNativeSocket(handle));
    }
#endif
    handle = InvalidHandle;
}
