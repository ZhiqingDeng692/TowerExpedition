#pragma once


enum class ConnectionState
{
    Disconnected,
    Connecting,
    Connected,
    Closing
};

enum class NetworkEventType
{
    Listening,
    Connected,
    Disconnected,
    PacketReceived,
    Error
};
