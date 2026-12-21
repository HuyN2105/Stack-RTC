#include "test_check.h"
#include <net/room_host.h>
#include <net/packet.h>

namespace {
namespace net = stack::net;

struct Winsock {
    Winsock() {
        WSADATA data{};
        check(WSAStartup(MAKEWORD(2, 2), &data) == 0, "Initialize Winsock");
    }
    ~Winsock() { WSACleanup(); }
};

struct LoopbackClient {
    LoopbackClient() : socketFd(socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) {
        check(socketFd != INVALID_SOCKET, "Create UDP test socket");
    }
    ~LoopbackClient() { closesocket(socketFd); }
    LoopbackClient(const LoopbackClient&) = delete;
    LoopbackClient& operator=(const LoopbackClient&) = delete;

    void connectTo(int port) const {
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(static_cast<unsigned short>(port));
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        check(connect(socketFd, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) == 0,
              "Connect UDP socket to the local host");
    }

    void sendPacket(std::span<const std::uint8_t> packet) const {
        const auto size = static_cast<int>(packet.size());
        check(send(socketFd, reinterpret_cast<const char*>(packet.data()), size, 0) == size,
              "Send complete UDP datagram");
    }

    bool canReceive(long waitMs) const {
        fd_set readable;
        FD_ZERO(&readable);
        FD_SET(socketFd, &readable);
        timeval timeout{waitMs / 1000, (waitMs % 1000) * 1000};
        const auto result = select(0, &readable, nullptr, nullptr, &timeout);
        check(result != SOCKET_ERROR, "Wait for a UDP datagram");
        return result > 0;
    }

    std::vector<std::uint8_t> receivePacket() const {
        check(canReceive(1500), "Timed out waiting for a UDP packet");
        std::array<std::uint8_t, STACK_UDP_MAX_BUFFER_SIZE> buffer{};
        const auto count = recv(socketFd, reinterpret_cast<char*>(buffer.data()), buffer.size(), 0);
        check(count > 0, "Receive nonempty UDP datagram");
        return {buffer.begin(), buffer.begin() + count};
    }

    std::uint16_t join(std::string_view name) const {
        sendPacket(net::makeJoin(name));
        const auto id = net::parseJoinAck(receivePacket());
        check(id && *id != 0, "Host should confirm join with a participant ID");
        return *id;
    }

    SOCKET socketFd;
};

int choosePort() {
    // Ask Windows for an available port so this test can run alongside Stack.
    const LoopbackClient probe;
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    check(bind(probe.socketFd, reinterpret_cast<const sockaddr*>(&address), sizeof(address)) == 0,
          "Reserve an available UDP port");
    int length = sizeof(address);
    check(getsockname(probe.socketFd, reinterpret_cast<sockaddr*>(&address), &length) == 0,
          "Read the reserved UDP port");
    return ntohs(address.sin_port);
}
}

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
