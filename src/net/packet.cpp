//
// Created by HuyN on 12/17/2026.
//
#include <net/packet.h>

namespace stack::net {
    constexpr std::uint8_t PROTOCOL_VERSION = 1;

    std::array<std::uint8_t, 2> makeJoin() {
        return {
            PROTOCOL_VERSION,
            static_cast<std::uint8_t>(PacketType::JOIN)
        };
    }

    std::array<std::uint8_t, 2> makeLeave() {
        return {PROTOCOL_VERSION, static_cast<std::uint8_t>(PacketType::LEAVE)};
    }

    std::array<std::uint8_t, 4> makeJoinAck(std::uint16_t participantId) {
        return {
            PROTOCOL_VERSION,
            static_cast<std::uint8_t>(PacketType::JOIN_ACK),
            static_cast<std::uint8_t>(participantId >> 8), // high byte
            static_cast<std::uint8_t>(participantId & 0xFF) // low
        };
    }

    bool isJoinPacket(std::span<const std::uint8_t> bytes) {
        return  bytes.size() == 2 &&
                bytes[0] == PROTOCOL_VERSION &&
                bytes[1] == static_cast<std::uint8_t>(PacketType::JOIN);
    }

    bool isLeavePacket(std::span<const std::uint8_t> bytes) {
        return bytes.size() == 2 &&
               bytes[0] == PROTOCOL_VERSION &&
               bytes[1] == static_cast<std::uint8_t>(PacketType::LEAVE);
    }

    std::optional<std::uint16_t> parseJoinAck(std::span<const std::uint8_t> bytes) {
        if (bytes.size() != 4 ||
            bytes[0] != PROTOCOL_VERSION ||
            bytes[1] != static_cast<std::uint8_t>(PacketType::JOIN_ACK))
        {
            return std::nullopt;
        }

        return (static_cast<std::uint16_t>(bytes[2]) << 8) | bytes[3];
    }
}
