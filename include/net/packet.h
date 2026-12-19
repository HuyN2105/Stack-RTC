//
// Created by HuyN on 12/17/2026.
//

#ifndef STACK_RTC_PACKET_H
#define STACK_RTC_PACKET_H

#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <span>

namespace stack::net {
    enum PacketType {
        JOIN = 1,
        JOIN_ACK = 2,
        LEAVE = 3,
    };

    // [Version (1 byte)][PacketType (1 byte)]
    std::array<uint8_t, 2> makeJoin();
    std::array<std::uint8_t, 2> makeLeave();
    // [Version (1 byte)][PacketType (1 byte)][ParticipantId high byte (1 byte)][ParticipantId low byte (1 byte)]
    std::array<uint8_t, 4> makeJoinAck(std::uint16_t participantId);
    // high byte and low byte basically means participantId consists of 2 bytes of uint8_t, so basically 255 * 256 + 255 = 65535, so the max participantId is 65535

    bool isJoinPacket(std::span<const std::uint8_t> bytes);
    bool isLeavePacket(std::span<const std::uint8_t> bytes);
    std::optional<std::uint16_t> parseJoinAck(std::span<const std::uint8_t> bytes);
}

#endif //STACK_RTC_PACKET_H
