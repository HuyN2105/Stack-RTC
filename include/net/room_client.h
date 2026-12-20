//
// Created by HuyN on 12/17/2026.
//

#ifndef STACK_RTC_ROOM_CLIENT_H
#define STACK_RTC_ROOM_CLIENT_H

// Error codes
#define STACK_UDP_SUCCESS 0
#define STACK_UDP_SOCKET_ERROR (-1)
#define STACK_UDP_BIND_ERROR (-2)
#define STACK_UDP_WINSOCK_ERROR (-3)
#define STACK_UDP_BUFFER_ERROR (-4)

#define STACK_WINSOCK_ERROR WSAGetLastError()

#ifndef STACK_ROOM_PORT
#define STACK_ROOM_PORT 43872
#endif

#ifndef STACK_UDP_MAX_BUFFER_SIZE
#define STACK_UDP_MAX_BUFFER_SIZE 2048
#endif

#include <net/packet.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
#include <vector>
#include <thread>
#include <iostream>
#include <string_view>
#include <chrono>
#include <syncstream>

class RoomClient {
public:
    RoomClient() = default;
    ~RoomClient();

    int init();

    // std::vector<sockaddr_in> searchForHosts(int timeoutMs = 5000);
    int connectToHost(const std::string& hostAddress, int port = STACK_ROOM_PORT,
                      std::string_view name = "Guest");
    int disconnect();
    int sendBuffer(std::span<const std::uint8_t> bytes) const;

private:
    sockaddr_in serverAddress = {};
    SOCKET UDPSocket = INVALID_SOCKET;

    [[nodiscard]] int broadcastMessagePacket(const std::uint8_t* data, std::size_t size);
    [[nodiscard]] int receiveMessagePacket(const std::uint8_t* data, std::size_t size);
    [[nodiscard]] int receiveVoicePacket(std::span<const std::uint8_t> bytes);
    [[nodiscard]] int broadcastVoicePacket(const std::uint8_t* data, std::size_t size);

    [[nodiscard]] int clientLoop(const std::stop_token& stopToken, std::string_view name);
    std::jthread receiverThread_;
};
#endif //STACK_RTC_ROOM_CLIENT_H
