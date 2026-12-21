#include "test_check.h"
#include <net/packet.h>

namespace net = stack::net;

int main() {
    const auto join = net::makeJoin("LAN Guest");
    check(net::parseJoinName(join) == "LAN Guest", "Named join should round trip");
    check(net::parseJoinName(net::makeJoin()) == "Guest", "Header-only join should default to Guest");
    const std::string longestName(net::maxParticipantNameBytes, 'a');
    check(net::parseJoinName(net::makeJoin(longestName)) == longestName, "Maximum-length name should round trip");
    check(net::makeJoin(longestName + 'a').empty(), "Overlong names should be rejected");
    check(net::makeJoin("   ").empty(), "Blank names should be rejected");
    check(!net::parseJoinName(std::array<std::uint8_t, 3>{1, net::JOIN, '\n'}),
          "A control character from the wire should be rejected");

    check(net::isLeavePacket(net::makeLeave()), "Leave should round trip");
    check(net::isHeartbeatPacket(net::makeHeartbeat()), "Heartbeat should round trip");
    check(!net::isHeartbeatPacket(net::makeLeave()), "Leave cannot be parsed as a heartbeat");
    check(net::makeJoinAck(0x1234) == std::array<std::uint8_t, 4>{1, net::JOIN_ACK, 0x12, 0x34},
          "Join acknowledgement should store the ID high byte first");
    check(net::parseJoinAck(net::makeJoinAck(0x1234)) == 0x1234, "Join acknowledgement ID should round trip");

    const std::array<std::uint8_t, 2> payload{0xAA, 0xBB};
    const auto packet = net::makeVoicePacket(0x1234, 0xFFFF, payload);
    check(packet == std::vector<std::uint8_t>{1, net::VOICE, 0x12, 0x34, 0xFF, 0xFF, 0xAA, 0xBB},
          "Voice packet should use the expected wire format");
    const auto voice = net::parseVoicePacket(packet);
    check(voice && voice->speakerId == 0x1234 && voice->sequence == 0xFFFF &&
          std::ranges::equal(voice->opus, payload), "Voice header and payload should round trip");
    check(!net::parseVoicePacket(std::span{packet}.first(net::voiceHeaderSize)),
          "Voice must have a payload");
    auto wrongVersion = packet;
    wrongVersion.front() = 2;
    check(!net::parseVoicePacket(wrongVersion), "Unsupported versions should be rejected");
    const std::vector<std::uint8_t> maxPayload(net::maxVoicePayloadSize, 0xAA);
    auto maxPacket = net::makeVoicePacket(1, 0, maxPayload);
    check(net::isVoicePacket(maxPacket), "Maximum-sized voice packet should be accepted");
    maxPacket.push_back(0);
    check(!net::isVoicePacket(maxPacket), "Oversized voice packet should be rejected");
}
