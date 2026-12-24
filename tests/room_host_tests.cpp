#include "udp_test_support.h"

namespace net = stack::net;
using namespace udp_test;

int main() {
    const Winsock winsock;
    const auto port = choosePort();
    RoomHost host;
    check(host.init(port) == STACK_UDP_SUCCESS, "Bind the room host");
    check(host.start() == STACK_UDP_SUCCESS, "Start the room host");

    const LoopbackClient p1, p2, p3;
    p1.connectTo(port);
    p2.connectTo(port);
    p3.connectTo(port);
    const auto p1Id = p1.join("P1");
    const auto p2Id = p2.join("P2");
    const auto p3Id = p3.join("P3");
    check(p1Id != p2Id && p1Id != p3Id && p2Id != p3Id, "All participants should have distinct IDs");

    // The relay treats the payload as opaque bytes. Codec behavior is tested separately.
    const std::array<std::uint8_t, 3> payload{0x11, 0x22, 0x33};
    const auto expected = net::makeVoicePacket(p1Id, 42, payload);
    p1.sendPacket(net::makeVoicePacket(0, 42, payload));
    check(p2.receivePacket() == expected && p3.receivePacket() == expected,
          "Relay should preserve the sequence and payload and stamp the sender's ID");
    check(!p1.canReceive(100), "Relay should not echo voice to its sender");

    p1.sendPacket(net::makeLeave());
    p1.sendPacket(net::makeVoicePacket(0, 43, payload));
    const auto rejoined = p1.join("P1 again");
    check(!p2.canReceive(100), "Voice sent between leaving and rejoining should not be relayed");
    check(rejoined == p1Id && p2.join("P2") == p2Id, "Rejoining should reuse the slot and preserve other IDs");
    check(host.stop() == STACK_UDP_SUCCESS, "Stop the room host cleanly");
}
