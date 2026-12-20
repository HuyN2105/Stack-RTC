//
// Created by HuyN on 12/17/2026.
//

#include "net/room_client.h"

namespace {
constexpr auto heartbeatInterval = std::chrono::seconds(2);
}

RoomClient::~RoomClient() {
    disconnect();
}

int RoomClient::init() {
    if (UDPSocket != INVALID_SOCKET) {
        return STACK_UDP_SOCKET_ERROR;
    }

    WSADATA winsock{};
    if (const int startupError = WSAStartup(MAKEWORD(2, 2), &winsock); startupError != 0) {
        return STACK_UDP_WINSOCK_ERROR;
    }

    UDPSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (UDPSocket == INVALID_SOCKET) {
        WSACleanup();
        return STACK_UDP_SOCKET_ERROR;
    }

    return STACK_UDP_SUCCESS;
}

int RoomClient::connectToHost(const std::string &hostAddress, int port, std::string_view name) {
    if (UDPSocket == INVALID_SOCKET || receiverThread_.joinable()) {
        return STACK_UDP_SOCKET_ERROR;
    }

    const auto joinPacket = stack::net::makeJoin(name);
    if (joinPacket.empty()) {
        return STACK_UDP_BUFFER_ERROR;
    }

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_port = htons(port);
    // Convert the host address from string to binary form
    if (inet_pton(AF_INET, hostAddress.c_str(), &serverAddress.sin_addr) <= 0) {
        disconnect();
        return STACK_UDP_SOCKET_ERROR;
    }

    if (connect(UDPSocket, reinterpret_cast<const sockaddr*>(&serverAddress),
        sizeof(serverAddress)) == SOCKET_ERROR ||
        sendBuffer(joinPacket) != STACK_UDP_SUCCESS)
    {
        disconnect();
        return STACK_UDP_SOCKET_ERROR;
    }

    receiverThread_ = std::jthread([this, displayName = std::string(name)](const std::stop_token& stopToken) {
        if (const int err = clientLoop(stopToken, displayName); err != STACK_UDP_SUCCESS) {
            std::cerr << "Error in receive loop: " << err << std::endl;
        }
    });

    return STACK_UDP_SUCCESS;
}

int RoomClient::disconnect() {
    if (UDPSocket == INVALID_SOCKET) {
        return STACK_UDP_SUCCESS;
    }

    if (receiverThread_.joinable()) {
        receiverThread_.request_stop();
        receiverThread_.join();
        sendBuffer(stack::net::makeLeave());
    }

    closesocket(UDPSocket);
    UDPSocket = INVALID_SOCKET;
    WSACleanup();
    return STACK_UDP_SUCCESS;
}

int RoomClient::sendBuffer(std::span<const std::uint8_t> bytes) const {
    if (UDPSocket == INVALID_SOCKET ||
        bytes.empty() ||
        bytes.size() > STACK_UDP_MAX_BUFFER_SIZE)
    {
        return STACK_UDP_BUFFER_ERROR;
    }

    const int size = static_cast<int>(bytes.size());
    const int sent = send(UDPSocket, reinterpret_cast<const char*>(bytes.data()), size, 0);

    return sent == size ? STACK_UDP_SUCCESS : STACK_UDP_SOCKET_ERROR;
}

int RoomClient::receiveVoicePacket(std::span<const std::uint8_t> bytes) {
    if (UDPSocket == INVALID_SOCKET ||
        bytes.empty() ||
        bytes.size() > STACK_UDP_MAX_BUFFER_SIZE)
    {
        return STACK_UDP_BUFFER_ERROR;
    }

    

}

int RoomClient::clientLoop(const std::stop_token& stopToken, std::string_view name) {
    std::optional<std::chrono::steady_clock::time_point> nextHeartbeat;
    while (!stopToken.stop_requested()) {
        const auto now = std::chrono::steady_clock::now();
        if (nextHeartbeat && now >= *nextHeartbeat) {
            if (const int err = sendBuffer(stack::net::makeHeartbeat()); err != STACK_UDP_SUCCESS) {
                return err;
            }
            nextHeartbeat = now + heartbeatInterval;
        }

        std::array<uint8_t, STACK_UDP_MAX_BUFFER_SIZE> buffer{};
        fd_set readable;
        FD_ZERO(&readable);
        FD_SET(UDPSocket, &readable);
        timeval timeout{.tv_sec = 0, .tv_usec = 200'000};

        const int ready = select(0, &readable, nullptr, nullptr, &timeout);
        if (ready == 0) {
            continue;
        }
        if (ready == SOCKET_ERROR) {
            return STACK_WINSOCK_ERROR;
        }

        const int bytes = recv(UDPSocket,
            reinterpret_cast<char *>(buffer.data()),
            static_cast<int>(buffer.size()),
            0);
        if (bytes == SOCKET_ERROR) {
            const int error = WSAGetLastError();
            if (error == WSAEMSGSIZE) {
                continue;
            }
            return error;
        }

        std::span<const uint8_t> packet{
            buffer.data(),
            static_cast<size_t>(bytes)
        };

        int err = STACK_UDP_SUCCESS;

        if (const auto id = stack::net::parseJoinAck(packet); id && !nextHeartbeat) {
            std::osyncstream(std::cout) << "Joined as " << name << " (P" << *id << ')' << std::endl;
            nextHeartbeat = std::chrono::steady_clock::now() + heartbeatInterval;
        } else if (stack::net::isVoicePacket(packet)) {
            err = receiveVoicePacket(packet);
        }

        if (err != STACK_UDP_SUCCESS) {
            return err;
        }
    }

    return STACK_UDP_SUCCESS;
}
