//
// Created by HuyN on 12/17/2026.
//

#ifndef STACK_RTC_ROOM_HOST_H
#define STACK_RTC_ROOM_HOST_H

// Error codes
#define STACK_UDP_SUCCESS 0
#define STACK_UDP_SOCKET_ERROR (-1)
#define STACK_UDP_BIND_ERROR (-2)
#define STACK_UDP_WINSOCK_ERROR (-3)
#define STACK_UDP_BUFFER_ERROR (-4)
#define STACK_UDP_VOICE_PACKET_ERROR (-5)

#define STACK_WINSOCK_ERROR WSAGetLastError()

#ifndef STACK_ROOM_PORT
#define STACK_ROOM_PORT 43872
#endif

#ifndef STACK_UDP_MAX_BUFFER_SIZE
#define STACK_UDP_MAX_BUFFER_SIZE 2048
#endif

#include <winsock2.h>
#include <ws2tcpip.h>

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <syncstream>
#include <thread>
#include <vector>

struct Participant {
    std::string name;
    sockaddr_in endpoint{};
    std::chrono::steady_clock::time_point lastSeen;
};

class RoomHost {
public:
    RoomHost() = default;
    ~RoomHost();

    int init(int port = STACK_ROOM_PORT);

    int start();
    int sendBuffer(const sockaddr_in& recipient, std::span<const std::uint8_t> bytes) const;
    int stop();
private:
    char * roomName = nullptr;
    sockaddr_in serverAddress = {};
    SOCKET UDPSocket = INVALID_SOCKET;
    // Slot index + 1 is the participant ID. Empty slots can be reused.
    std::vector<std::optional<Participant>> participants;

    [[nodiscard]] int serverLoop(const std::stop_token& stopToken);
    std::jthread serverThread_;

    int handleClientJoin(const sockaddr_in& sender, std::string_view name);
    std::vector<std::optional<Participant>>::iterator findParticipant(const sockaddr_in& sender);
    int handleMessagePacket(const sockaddr_in& sender, std::span<const std::uint8_t> bytes);
    int handleVoicePacket(const sockaddr_in& sender, std::span<const std::uint8_t> bytes);

    static bool sameEndpoint(const sockaddr_in& a, const sockaddr_in& b);
};

#endif //STACK_RTC_ROOM_HOST_H
