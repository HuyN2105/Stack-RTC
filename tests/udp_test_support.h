#pragma once

#include "test_check.h"
#include <net/room_host.h>
#include <net/packet.h>

namespace udp_test {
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
        sendPacket(stack::net::makeJoin(name));
        const auto id = stack::net::parseJoinAck(receivePacket());
        check(id && *id != 0, "Host should confirm join with a participant ID");
        return *id;
    }

    SOCKET socketFd;
};

inline int choosePort() {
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
