//
// Created by HuyN on 12/17/2026.
//

#ifndef STACK_RTC_PACKET_H
#define STACK_RTC_PACKET_H

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace stack::net {
    inline constexpr std::size_t maxParticipantNameBytes = 32;

    enum PacketType {
        JOIN = 1,
        JOIN_ACK = 2,
        LEAVE = 3,
        HEARTBEAT = 4,
        MESSAGE = 5,
        VOICE = 6,
    };

    inline constexpr std::size_t voiceHeaderSize = 6;
    inline constexpr std::size_t maxVoicePacketSize = 1200;
    inline constexpr std::size_t maxVoicePayloadSize = maxVoicePacketSize - voiceHeaderSize;

    struct VoicePacketView {
        std::uint16_t speakerId;
        std::uint16_t sequence;
        std::span<const std::uint8_t> opus;
    };

    // [Version (1 byte)][PacketType (1 byte)]
    std::array<uint8_t, 2> makeJoin();
    std::vector<std::uint8_t> makeJoin(std::string_view name);
    std::array<std::uint8_t, 2> makeLeave();
    std::array<uint8_t, 2> makeHeartbeat();
    // [Version (1 byte)][PacketType (1 byte)][ParticipantId high byte (1 byte)][ParticipantId low byte (1 byte)]
    std::array<uint8_t, 4> makeJoinAck(std::uint16_t participantId);
    // std::vector<uint8_t> makeMessagePacket(
    //     std::uint16_t speakerId,
    //     std::uint16_t sequence,
    //     std::span<const std::uint8_t> opus
    // );
    std::vector<uint8_t> makeVoicePacket(
        std::uint16_t speakerId,
        std::uint16_t sequence,
        std::span<const std::uint8_t> opus
    );

    // ################################################ //

    bool isValidParticipantName(std::string_view name);
    bool isJoinPacket(std::span<const std::uint8_t> bytes);
    std::optional<std::string_view> parseJoinName(std::span<const std::uint8_t> bytes);
    bool isLeavePacket(std::span<const std::uint8_t> bytes);
    bool isHeartbeatPacket(std::span<const std::uint8_t> bytes);
    std::optional<std::uint16_t> parseJoinAck(std::span<const std::uint8_t> bytes);
    bool isVoicePacket(std::span<const std::uint8_t> bytes);
    std::optional<VoicePacketView> parseVoicePacket(std::span<const std::uint8_t> bytes);
}

#endif //STACK_RTC_PACKET_H
