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
#define STACK_UDP_VOICE_PACKET_ERROR (-5)
#define STACK_UDP_CODEC_ERROR (-6)

#define STACK_WINSOCK_ERROR WSAGetLastError()

#ifndef STACK_ROOM_PORT
#define STACK_ROOM_PORT 43872
#endif

#ifndef STACK_UDP_MAX_BUFFER_SIZE
#define STACK_UDP_MAX_BUFFER_SIZE 2048
#endif

#include <winsock2.h>
#include <ws2tcpip.h>

#include <chrono>
#include <deque>
#include <iostream>
#include <map>
#include <string>
#include <string_view>
#include <syncstream>
#include <thread>
#include <vector>

#include "audio/audio_codec.h"
#include "audio/audio_device.h"
#include "audio/audio_mixer.h"
#include "audio/audio_queue.h"
#include "net/packet.h"

class RoomClient {
public:
    explicit RoomClient(AudioQueue& captureQueue, AudioQueue& playbackQueue)
    : captureQueue_(captureQueue), playbackQueue_(playbackQueue) {}

    ~RoomClient();

    int init();

    // std::vector<sockaddr_in> searchForHosts(int timeoutMs = 5000);
    int connectToHost(const std::string& hostAddress, int port = STACK_ROOM_PORT,
                      std::string_view name = "Guest");
    int disconnect();
    int sendBuffer(std::span<const std::uint8_t> bytes) const;

private:
    struct SpeakerState {
        AudioCodec decoder_;
        std::deque<PcmBlock> pending;
    };

    sockaddr_in serverAddress = {};
    SOCKET UDPSocket = INVALID_SOCKET;

    std::atomic<bool> joinConfirmed_{false};

    [[nodiscard]] int handleMessagePacket(const std::uint8_t* data, std::size_t size);
    [[nodiscard]] int sendMessagePacket(const std::uint8_t* data, std::size_t size);
    [[nodiscard]] int handleVoicePacket(std::span<const std::uint8_t> bytes);

    [[nodiscard]] int voiceSendLoop(const std::stop_token& stopToken) const;
    [[nodiscard]] int sendVoicePacket(std::span<const uint8_t> opusBytes, std::uint16_t sequence) const;
    std::jthread voiceSendThread_;

    AudioQueue& captureQueue_;
    AudioQueue& playbackQueue_;
    AudioCodec encoder_;
    std::map<std::uint16_t, SpeakerState> speakers_;
    void mixNextBlock();

    [[nodiscard]] int clientLoop(const std::stop_token &stopToken, std::string_view name);
    std::jthread clientThread_;
};
#endif //STACK_RTC_ROOM_CLIENT_H
