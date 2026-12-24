//
// Created by HuyN on 12/17/2026.
//

#include "net/room_client.h"

#include <ranges>

namespace {
constexpr auto heartbeatInterval = std::chrono::seconds(2);
}

RoomClient::~RoomClient() {
    disconnect();
}

// Open one UDP socket for outgoing voice and replies from the relay.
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

// Send JOIN now. The receive thread confirms membership when JOIN_ACK arrives.
int RoomClient::connectToHost(const std::string &hostAddress, int port, std::string_view name) {
    if (UDPSocket == INVALID_SOCKET || clientThread_.joinable()) {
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

    if (const int error = encoder_.createEncoder(AudioDevice::sampleRate, AudioDevice::channels);
        error != OPUS_OK) {
        std::cerr << "Opus encoder initialization failed: " << opus_strerror(error) << '\n';
        disconnect();
        return STACK_UDP_CODEC_ERROR;
    }

    // UDP connect sets the destination for send and filters incoming datagrams by peer.
    if (connect(UDPSocket, reinterpret_cast<const sockaddr*>(&serverAddress),
        sizeof(serverAddress)) == SOCKET_ERROR ||
        sendBuffer(joinPacket) != STACK_UDP_SUCCESS)
    {
        disconnect();
        return STACK_UDP_SOCKET_ERROR;
    }

    joinConfirmed_.store(false);

    voiceSendThread_ = std::jthread([this](const std::stop_token& stopToken) {
        if (const int err = voiceSendLoop(stopToken); err != STACK_UDP_SUCCESS) {
            std::cerr << "Error in voice send loop: " << err << std::endl;
        }
    });

    // Keep a copy of the display name because the caller's string_view can expire.
    clientThread_ = std::jthread([this, displayName = std::string(name)](const std::stop_token& stopToken) {
        if (const int err = clientLoop(stopToken, displayName); err != STACK_UDP_SUCCESS) {
            std::cerr << "Error in receive loop: " << err << std::endl;
        }
    });

    return STACK_UDP_SUCCESS;
}

// Stop both socket users before sending LEAVE and closing Winsock.
int RoomClient::disconnect() {
    if (UDPSocket == INVALID_SOCKET) {
        return STACK_UDP_SUCCESS;
    }

    const bool joinWasSent = clientThread_.joinable();

    voiceSendThread_.request_stop();
    clientThread_.request_stop();

    if (voiceSendThread_.joinable()) {
        voiceSendThread_.join();
    }
    if (clientThread_.joinable()) {
        clientThread_.join();
    }
    if (joinWasSent) {
        sendBuffer(stack::net::makeLeave());
    }

    closesocket(UDPSocket);
    UDPSocket = INVALID_SOCKET;
    WSACleanup();
    return STACK_UDP_SUCCESS;
}

// Send one complete protocol packet per datagram.
int RoomClient::sendBuffer(const std::span<const std::uint8_t> bytes) const {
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

// Decode while the packet still points into the receive buffer.
int RoomClient::handleVoicePacket(const std::span<const std::uint8_t> bytes) {
    if (UDPSocket == INVALID_SOCKET ||
        bytes.empty() ||
        bytes.size() > STACK_UDP_MAX_BUFFER_SIZE)
    {
        return STACK_UDP_BUFFER_ERROR;
    }

    const auto voice = stack::net::parseVoicePacket(bytes);
    if (!voice || voice->speakerId == 0) {
        return STACK_UDP_SUCCESS; // Drop datagram and keep listening
    }

    constexpr int framesPerPacket = AudioCodec::framesPerPacket;
    constexpr auto channels = AudioDevice::channels;
    PcmBlock pcm{};

    // Each speaker needs independent Opus history. Construct the codec in its map entry.
    auto [it, inserted] = speakers_.try_emplace(voice->speakerId);

    if (inserted) {
        if (const int err = it->second.decoder_.createDecoder(AudioDevice::sampleRate, AudioDevice::channels); err != OPUS_OK) {
            speakers_.erase(it);
            return STACK_UDP_CODEC_ERROR;
        }
    }

    const int frames = it->second.decoder_.decode(
        voice->opus.data(), static_cast<int>(voice->opus.size()),
        pcm.data(), framesPerPacket
    );
    if (frames == framesPerPacket) {
        auto& pending = it->second.pending;
        // Limit each speaker to 60 ms of queued PCM by dropping the oldest block first.
        if (pending.size() >= 3) {
            pending.pop_front();
        }
        pending.push_back(pcm);
    }

    return STACK_UDP_SUCCESS;
}

// Wait for the room ACK and a full 20 ms of stereo input before encoding.
int RoomClient::voiceSendLoop(const std::stop_token& stopToken) const {
    constexpr int framesPerPacket = AudioCodec::framesPerPacket;
    std::array<float, framesPerPacket * AudioDevice::channels> pcm{};
    std::array<uint8_t, stack::net::maxVoicePayloadSize> opus{};
    std::uint16_t sequence = 0;

    while (!stopToken.stop_requested()) {
        if (!joinConfirmed_.load() || !captureQueue_.tryPopExact(pcm)) {
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
            continue;
        }

        const int bytes = encoder_.encode(
            pcm.data(), framesPerPacket,
            opus.data(), static_cast<int>(opus.size())
        );

        if (bytes < 0) {
            std::cerr << "Opus encode failed: " << opus_strerror(bytes) << '\n';
            return STACK_UDP_CODEC_ERROR;
        }

        // Opus returns a variable byte count even with a fixed PCM duration.
        const auto payload = std::span<uint8_t>(opus.data(), static_cast<size_t>(bytes));
        if (const int err = sendVoicePacket(payload, sequence);
            err != STACK_UDP_SUCCESS) {
            return err;
        }

        sequence++;
    }

    return STACK_UDP_SUCCESS;
}

// ID zero is a placeholder for the ID assigned by the relay.
int RoomClient::sendVoicePacket(const std::span<const uint8_t> opusBytes, const std::uint16_t sequence) const {
    const auto packet = stack::net::makeVoicePacket(0, sequence, opusBytes);
    if (!packet.data()) {
        return STACK_UDP_SUCCESS;
    }
    return sendBuffer(packet);
}

// Take one block per ready speaker so overlapping voices share one playback interval.
void RoomClient::mixNextBlock() {
    std::vector<SpeakerBlock> inputs;
    inputs.reserve(speakers_.size());

    for (auto &[decoder_, pending]: speakers_ | std::views::values) {
        if (!pending.empty()) {
            // The mixer borrows this front block. Keep it alive until mixing finishes.
            inputs.push_back({.pcm = pending.front()});
        }
    }

    if (inputs.empty()) {
        return;
    }

    const auto mixed = mixVoiceBlocks(inputs);
    // A full playback queue drops this interval. Advance the speakers to bound delay.
    playbackQueue_.tryPush(mixed);

    for (auto &[decoder_, pending]: speakers_ | std::views::values) {
        if (!pending.empty()) {
            pending.pop_front();
        }
    }
}

// This thread owns all speaker state and schedules mixing alongside UDP reception.
int RoomClient::clientLoop(const std::stop_token& stopToken, std::string_view name) {
    std::optional<std::chrono::steady_clock::time_point> nextHeartbeat;
    using clock = std::chrono::steady_clock;
    constexpr auto interval = std::chrono::milliseconds(20);
    auto nextMix = clock::now() + interval;
    while (!stopToken.stop_requested()) {
        const auto now = clock::now();

        // Check the clock even during continuous traffic, when select may never time out.
        if (now >= nextMix) {
            mixNextBlock();
            nextMix += interval;

            // Skip missed deadlines to avoid a burst of catch-up mixes.
            if (nextMix < now) {
                nextMix = now + interval;
            }
        }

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
        // Winsock expects microseconds. Poll immediately if processing used the remaining time.
        const auto remaining = std::chrono::duration_cast<std::chrono::microseconds>(
            nextMix - clock::now()
            );
        timeval timeout{
            .tv_sec = 0,
            .tv_usec = static_cast<long>(std::max<std::int64_t>(0, remaining.count()))
        };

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

        const std::span<const uint8_t> packet{
            buffer.data(),
            static_cast<size_t>(bytes)
        };

        int err = STACK_UDP_SUCCESS;

        // The first ACK enables the sender and starts heartbeats, even during silence.
        if (const auto id = stack::net::parseJoinAck(packet); id && !nextHeartbeat) {
            std::osyncstream(std::cout) << "Joined as " << name << " (P" << *id << ')' << std::endl;
            nextHeartbeat = std::chrono::steady_clock::now() + heartbeatInterval;
            joinConfirmed_.store(true);
        } else if (stack::net::isVoicePacket(packet)) {
            err = handleVoicePacket(packet);
        }

        if (err != STACK_UDP_SUCCESS) {
            return err;
        }
    }

    return STACK_UDP_SUCCESS;
}
