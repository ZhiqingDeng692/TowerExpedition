#include "Network/PacketCodec.h"

#include <limits>
#include <stdexcept>


PacketCodec::PacketCodec(std::size_t maxPacketSize)
    : maxPacketSize(maxPacketSize)
{
    if (maxPacketSize == 0 ||
        maxPacketSize > std::numeric_limits<std::uint32_t>::max())
    {
        throw std::invalid_argument("Maximum packet size is out of range");
    }
}

PacketCodec::ByteBuffer PacketCodec::encode(const std::string& payload) const
{
    if (payload.empty())
    {
        throw std::invalid_argument("Packet payload must not be empty");
    }

    if (payload.size() > maxPacketSize)
    {
        throw std::invalid_argument("Packet payload exceeds the size limit");
    }

    const auto payloadSize = static_cast<std::uint32_t>(payload.size());
    ByteBuffer packet(4 + payload.size());
    packet[0] = static_cast<std::uint8_t>((payloadSize >> 24) & 0xff);
    packet[1] = static_cast<std::uint8_t>((payloadSize >> 16) & 0xff);
    packet[2] = static_cast<std::uint8_t>((payloadSize >> 8) & 0xff);
    packet[3] = static_cast<std::uint8_t>(payloadSize & 0xff);

    for (std::size_t i = 0; i < payload.size(); ++i)
    {
        packet[4 + i] = static_cast<std::uint8_t>(payload[i]);
    }

    return packet;
}

bool PacketCodec::append(
    const std::uint8_t* data,
    std::size_t length,
    std::vector<std::string>& packets
)
{
    lastError.clear();

    if (length > 0 && data == nullptr)
    {
        lastError = "Received a null data pointer";
        receiveBuffer.clear();
        return false;
    }

    if (length == 0)
    {
        return true;
    }

    receiveBuffer.insert(receiveBuffer.end(), data, data + length);

    std::size_t offset = 0;
    while (receiveBuffer.size() - offset >= 4)
    {
        const std::uint32_t payloadSize =
            (static_cast<std::uint32_t>(receiveBuffer[offset]) << 24) |
            (static_cast<std::uint32_t>(receiveBuffer[offset + 1]) << 16) |
            (static_cast<std::uint32_t>(receiveBuffer[offset + 2]) << 8) |
            static_cast<std::uint32_t>(receiveBuffer[offset + 3]);

        if (payloadSize == 0)
        {
            lastError = "Empty packets are not allowed";
            receiveBuffer.clear();
            return false;
        }

        if (payloadSize > maxPacketSize)
        {
            lastError = "Packet payload exceeds the size limit";
            receiveBuffer.clear();
            return false;
        }

        const std::size_t frameSize = 4 + static_cast<std::size_t>(payloadSize);
        if (receiveBuffer.size() - offset < frameSize)
        {
            break;
        }

        const auto payloadBegin = receiveBuffer.begin() + offset + 4;
        packets.emplace_back(payloadBegin, payloadBegin + payloadSize);
        offset += frameSize;
    }

    if (offset > 0)
    {
        receiveBuffer.erase(receiveBuffer.begin(), receiveBuffer.begin() + offset);
    }

    return true;
}

bool PacketCodec::append(
    const ByteBuffer& data,
    std::vector<std::string>& packets
)
{
    return append(data.data(), data.size(), packets);
}

const std::string& PacketCodec::getLastError() const
{
    return lastError;
}

std::size_t PacketCodec::getBufferedByteCount() const
{
    return receiveBuffer.size();
}

void PacketCodec::reset()
{
    receiveBuffer.clear();
    lastError.clear();
}
