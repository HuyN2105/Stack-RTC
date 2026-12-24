//
// Created by HuyN on 12/17/2026.
//
#include <net/packet.h>

namespace stack::net {
    // All packet types start with one version byte and one type byte.
    constexpr std::uint8_t PROTOCOL_VERSION = 1;

    std::array<std::uint8_t, 2> makeJoin() {
        return {
            PROTOCOL_VERSION,
            static_cast<std::uint8_t>(PacketType::JOIN)
        };
    }

    // The name occupies the rest of the datagram, without a trailing null byte.
    std::vector<std::uint8_t> makeJoin(std::string_view name) {
        if (!isValidParticipantName(name)) {
            return {};
        }
        const auto header = makeJoin();
        std::vector<std::uint8_t> packet(header.begin(), header.end());
        packet.insert(packet.end(), name.begin(), name.end());
        return packet;
    }

    std::array<std::uint8_t, 2> makeLeave() {
        return {
            PROTOCOL_VERSION,
            static_cast<std::uint8_t>(PacketType::LEAVE)
        };
    }

    std::array<std::uint8_t, 2> makeHeartbeat() {
        return {
            PROTOCOL_VERSION,
            static_cast<std::uint8_t>(PacketType::HEARTBEAT)
        };
    }

    // Send the assigned 16-bit ID high byte first.
    std::array<std::uint8_t, 4> makeJoinAck(std::uint16_t participantId) {
        return {
            PROTOCOL_VERSION,
            static_cast<std::uint8_t>(PacketType::JOIN_ACK),
            static_cast<std::uint8_t>(participantId >> 8), // high byte
            static_cast<std::uint8_t>(participantId & 0xFF) // low
        };
    }

    // Write the six-byte header followed by one variable-length Opus payload.
    std::vector<uint8_t> makeVoicePacket(
        const std::uint16_t speakerId,
        const std::uint16_t sequence,
        std::span<const std::uint8_t> opus
        ) {

        if (opus.empty() || opus.size() > maxVoicePayloadSize) {
            return {};
        }

        std::vector<uint8_t> packet;

        packet.push_back(PROTOCOL_VERSION);
        packet.push_back(PacketType::VOICE);
        packet.push_back(static_cast<std::uint8_t>(speakerId / 256));
        packet.push_back(static_cast<std::uint8_t>(speakerId % 256));
        packet.push_back(static_cast<std::uint8_t>(sequence / 256));
        packet.push_back(static_cast<std::uint8_t>(sequence % 256));

        packet.insert(packet.end(), opus.begin(), opus.end());
        return packet;
    }

    // ################################################ //

    // Enforce the wire limit in bytes and reject control characters and blank names.
    bool isValidParticipantName(std::string_view name) {
        return !name.empty() && name.size() <= maxParticipantNameBytes &&
               name.find_first_not_of(' ') != std::string_view::npos &&
               std::ranges::none_of(name, [](unsigned char byte) {
                   return byte < 0x20 || byte == 0x7f;
               });
    }

    bool isJoinPacket(std::span<const std::uint8_t> bytes) {
        return parseJoinName(bytes).has_value();
    }

    // A two-byte JOIN selects Guest. Longer packets borrow the name from the input.
    std::optional<std::string_view> parseJoinName(std::span<const std::uint8_t> bytes) {
        if (bytes.size() < 2 || bytes.size() > 2 + maxParticipantNameBytes ||
            bytes[0] != PROTOCOL_VERSION ||
            bytes[1] != static_cast<std::uint8_t>(PacketType::JOIN)) {
            return std::nullopt;
        }
        if (bytes.size() == 2) {
            return "Guest";
        }

        const std::string_view name(reinterpret_cast<const char*>(bytes.data() + 2), bytes.size() - 2);
        if (!isValidParticipantName(name)) {
            return std::nullopt;
        }
        return name;
    }

    bool isLeavePacket(std::span<const std::uint8_t> bytes) {
        return bytes.size() == 2 &&
               bytes[0] == PROTOCOL_VERSION &&
               bytes[1] == static_cast<std::uint8_t>(PacketType::LEAVE);
    }

    bool isHeartbeatPacket(std::span<const std::uint8_t> bytes) {
        return bytes.size() == 2 &&
               bytes[0] == PROTOCOL_VERSION &&
               bytes[1] == static_cast<std::uint8_t>(PacketType::HEARTBEAT);
    }

    // Reassemble the two bytes of the participant ID in network order.
    std::optional<std::uint16_t> parseJoinAck(std::span<const std::uint8_t> bytes) {
        if (bytes.size() != 4 ||
            bytes[0] != PROTOCOL_VERSION ||
            bytes[1] != static_cast<std::uint8_t>(PacketType::JOIN_ACK))
        {
            return std::nullopt;
        }

        return (static_cast<std::uint16_t>(bytes[2]) << 8) | bytes[3];
    }

    // Require the full header and at least one payload byte before reading any fields.
    bool isVoicePacket(std::span<const std::uint8_t> bytes) {
        return  bytes.size() > voiceHeaderSize &&
                bytes.size() <= maxVoicePacketSize &&
                bytes[0] == PROTOCOL_VERSION &&
                bytes[1] == static_cast<std::uint8_t>(PacketType::VOICE);
    }

    // The Opus span is valid only while the original packet remains intact.
    std::optional<VoicePacketView> parseVoicePacket(std::span<const std::uint8_t> bytes) {
        if (!isVoicePacket(bytes)) {
            return std::nullopt;
        }

        return VoicePacketView{
            .speakerId = static_cast<std::uint16_t>(bytes[2] << 8 | bytes[3]),
            .sequence = static_cast<std::uint16_t>(bytes[4] << 8 | bytes[5]),
            .opus = bytes.subspan(voiceHeaderSize)
        };
    }
}
