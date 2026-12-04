#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>


// Encodes and decodes TCP packets that use a 4-byte big-endian length prefix.
class PacketCodec
{
public:
    using ByteBuffer = std::vector<std::uint8_t>;

    static constexpr std::size_t DefaultMaxPacketSize = 1024 * 1024;

    explicit PacketCodec(std::size_t maxPacketSize = DefaultMaxPacketSize);

    // Encodes one non-empty payload. Throws std::invalid_argument when invalid.
    ByteBuffer encode(const std::string& payload) const;

    // Appends bytes received from TCP and extracts every complete payload.
    // Returns false and clears buffered data when an invalid frame is found.
    bool append(
        const std::uint8_t* data,
        std::size_t length,
        std::vector<std::string>& packets
    );

    bool append(const ByteBuffer& data, std::vector<std::string>& packets);

    const std::string& getLastError() const;
    std::size_t getBufferedByteCount() const;
    void reset();

private:
    std::size_t maxPacketSize;
    ByteBuffer receiveBuffer;
    std::string lastError;
};
