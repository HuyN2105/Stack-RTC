//
// Created by HuyN on 12/17/2026.
//

#include "net/room_host.h"
#include <net/packet.h>

namespace {
constexpr auto participantTimeout = std::chrono::seconds(10);
}

RoomHost::~RoomHost() {
    stop();
}

int RoomHost::init(const int port) {
    WSADATA winsock{};
    const int startupError = WSAStartup(MAKEWORD(2, 2), &winsock);
    if (startupError != 0) {
        return STACK_UDP_WINSOCK_ERROR;
    }

    UDPSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (UDPSocket == INVALID_SOCKET) {
        WSACleanup();
        return STACK_UDP_SOCKET_ERROR;
    }

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htons(port);

    if (bind(UDPSocket, reinterpret_cast<const sockaddr*>(&serverAddress), sizeof(serverAddress)) == SOCKET_ERROR) {
        stop();
        return STACK_UDP_BIND_ERROR;
    }

    return STACK_UDP_SUCCESS;
}

int RoomHost::start() {
    if (UDPSocket == INVALID_SOCKET) {
        return STACK_UDP_SOCKET_ERROR;
    }

    serverThread_ = std::jthread([this](const std::stop_token& stopToken) {
        if (const int err = serverLoop(stopToken); err != STACK_UDP_SUCCESS) {
            std::cerr << "Error in server loop: " << err << std::endl;
        }
    });

    return STACK_UDP_SUCCESS;
}

int RoomHost::sendBuffer(const sockaddr_in& recipient, const std::span<const std::uint8_t> bytes) const {
    if (UDPSocket == INVALID_SOCKET ||
        bytes.empty() ||
        bytes.size() > STACK_UDP_MAX_BUFFER_SIZE)
    {
        return STACK_UDP_BUFFER_ERROR;
    }

    const int size = static_cast<int>(bytes.size());
    const int sent = sendto(UDPSocket,
        reinterpret_cast<const char*>(bytes.data()),
        size,
        0,
        reinterpret_cast<const sockaddr*>(&recipient),
        sizeof(recipient));

    return sent == size ? STACK_UDP_SUCCESS : STACK_UDP_SOCKET_ERROR;
}

int RoomHost::stop() {
    if (UDPSocket == INVALID_SOCKET) {
        return STACK_UDP_SUCCESS;
    }

    if (serverThread_.joinable()) {
        serverThread_.request_stop();
        serverThread_.join();
    }

    participants.clear();
    closesocket(UDPSocket);
    UDPSocket = INVALID_SOCKET;
    WSACleanup();
    return STACK_UDP_SUCCESS;
}

int RoomHost::serverLoop(const std::stop_token& stopToken) {
    std::array<uint8_t, STACK_UDP_MAX_BUFFER_SIZE> buffer{};

    while (!stopToken.stop_requested()) {
        const auto now = std::chrono::steady_clock::now();
        for (std::size_t index = 0; index < participants.size(); ++index) {
            auto& participant = participants[index];
            if (participant && now - participant->lastSeen >= participantTimeout) {
                std::osyncstream(std::cout) << participant->name << " (P" << index + 1
                                           << ") timed out." << std::endl;
                participant.reset();
            }
        }

        fd_set readable;
        FD_ZERO(&readable);
        FD_SET(UDPSocket, &readable);

        timeval timeout{0, 200'000};
        const int ready = select(0, &readable, nullptr, nullptr, &timeout);
        if (ready == 0) {
            continue;
        }
        if (ready == SOCKET_ERROR) {
            return WSAGetLastError();
        }

        sockaddr_in sender{};
        int senderSize = sizeof(sender);

        const int bytes = recvfrom(UDPSocket,
            reinterpret_cast<char *>(buffer.data()),
            static_cast<int>(buffer.size()),
            0,
            reinterpret_cast<sockaddr*>(&sender),
            &senderSize);

        if (bytes == SOCKET_ERROR) {
            const int error = WSAGetLastError();
            if (error == WSAEMSGSIZE || error == WSAECONNRESET) {
                continue;
            }
            return error;
        }

        const std::span<const uint8_t> packet{
            buffer.data(),
            static_cast<size_t>(bytes)
        };

        int err = STACK_UDP_SUCCESS;

        // Packet processing
        if (const auto name = stack::net::parseJoinName(packet)) {
            err = handleClientJoin(sender, *name);
        } else if (stack::net::isLeavePacket(packet)) {
            const auto participant = findParticipant(sender);
            if (participant != participants.end()) {
                const auto id = participant - participants.begin() + 1;
                std::osyncstream(std::cout) << (*participant)->name << " (P" << id
                                           << ") left." << std::endl;
                participant->reset();
            }
        } else if (stack::net::isHeartbeatPacket(packet)) {
            const auto participant = findParticipant(sender);
            if (participant != participants.end()) {
                (*participant)->lastSeen = std::chrono::steady_clock::now();
            }
        } else if (stack::net::isVoicePacket(packet)) {
            err = handleVoicePacket(sender, packet);
        }

        if (err != STACK_UDP_SUCCESS) {
            std::cerr << "Error handling packet: " << err << std::endl;
        }
    }

    return STACK_UDP_SUCCESS;
}

int RoomHost::handleClientJoin(const sockaddr_in &sender, std::string_view name) {
    const auto now = std::chrono::steady_clock::now();
    const auto existing = findParticipant(sender);
    if (existing != participants.end()) {
        (*existing)->lastSeen = now;
        const auto id = static_cast<std::uint16_t>(existing - participants.begin() + 1);
        return sendBuffer(sender, stack::net::makeJoinAck(id));
    }

    const auto freeSlot = std::ranges::find_if(participants, [](const auto& peer) {
        return !peer;
    });
    const auto index = static_cast<std::size_t>(freeSlot - participants.begin());
    if (index >= UINT16_MAX) {
        return STACK_UDP_BUFFER_ERROR;
    }

    if (freeSlot == participants.end()) {
        participants.emplace_back();
    }
    participants[index].emplace(Participant{std::string(name), sender, now});

    const auto id = static_cast<std::uint16_t>(index + 1);
    const int sent = sendBuffer(sender, stack::net::makeJoinAck(id));
    if (sent != STACK_UDP_SUCCESS) {
        participants[index].reset();
        return sent;
    }
    std::osyncstream(std::cout) << participants[index]->name << " joined as P" << id << std::endl;
    return STACK_UDP_SUCCESS;
}

std::vector<std::optional<Participant>>::iterator RoomHost::findParticipant(const sockaddr_in& sender) {
    return std::ranges::find_if(participants, [&](const auto& peer) {
        return peer && sameEndpoint(peer->endpoint, sender);
    });
}


int RoomHost::handleVoicePacket(const sockaddr_in& sender, std::span<const std::uint8_t> bytes) {
    const auto speaker = findParticipant(sender);
    if (speaker == participants.end() || !*speaker) {
        return STACK_UDP_VOICE_PACKET_ERROR;
    }

    const auto voicePacket = stack::net::parseVoicePacket(bytes);
    if (!voicePacket) {
        return STACK_UDP_VOICE_PACKET_ERROR;
    }

    const auto completeVoicePacket = stack::net::makeVoicePacket(speaker - participants.begin() + 1, voicePacket->sequence, voicePacket->opus);
    if (!completeVoicePacket.data()) {
        return STACK_UDP_VOICE_PACKET_ERROR;
    }

    int result = STACK_UDP_SUCCESS;
    for (const auto &participant : participants) {
        if (!participant && sameEndpoint(participant->endpoint, sender)) {
            continue;
        }

        const int err = sendBuffer(participant->endpoint, completeVoicePacket);
        if (err != STACK_UDP_SUCCESS && result == STACK_UDP_SUCCESS) {
            result = err;
        }
    }

    return result;
}

bool RoomHost::sameEndpoint(const sockaddr_in &a, const sockaddr_in &b) {
    return  a.sin_addr.s_addr == b.sin_addr.s_addr &&
            a.sin_port == b.sin_port;
}
