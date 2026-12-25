#include <array>
#include <chrono>
#include <cmath>
#include <numbers>
#include <thread>

#include "net/room_client.h"
#include "udp_test_support.h"

namespace {
using namespace std::chrono_literals;

// Each frequency completes a whole number of cycles in a 20 ms block.
constexpr std::array frequencies{450, 850, 1450};
constexpr auto frames = AudioCodec::framesPerPacket;
constexpr auto channels = AudioDevice::channels;

double phase(int frequency, unsigned frame) {
    return 2.0 * std::numbers::pi * frequency * frame / AudioDevice::sampleRate;
}

// Feed a distinct numerical signal into each microphone queue.
PcmBlock inputBlock(int frequency) {
    PcmBlock block{};
    for (unsigned i = 0; i < frames; ++i) {
        const auto value = static_cast<float>(0.15 * std::sin(phase(frequency, i)));
        block[i * channels] = value;
        block[i * channels + 1] = value;
    }
    return block;
}

// Measure one frequency in the left channel. Opus delay can shift its phase.
double amplitude(const PcmBlock& block, int frequency) {
    double sine = 0.0, cosine = 0.0;
    for (unsigned i = 0; i < frames; ++i) {
        const double angle = phase(frequency, i);
        sine += block[i * channels] * std::sin(angle);
        cosine += block[i * channels] * std::cos(angle);
    }
    return 2.0 * std::hypot(sine, cosine) / frames;
}

struct Player {
    AudioQueue capture, playback;
    RoomClient client{capture, playback};
};

// A block counts only if every other active player is present at the same time.
void runPhase(std::array<Player, 3>& players, bool p2Connected) {
    const std::array active{true, p2Connected, true};
    const std::array inputs{inputBlock(frequencies[0]), inputBlock(frequencies[1]),
                            inputBlock(frequencies[2])};
    std::array<int, 3> matches{};
    auto next = std::chrono::steady_clock::now();
    for (int tick = 0; tick < 60; ++tick) {
        for (int i = 0; i < 3; ++i) {
            if (active[i]) {
                check(players[i].capture.tryPush(inputs[i]), "Client fell behind microphone input");
            }
        }
        next += 20ms;
        std::this_thread::sleep_until(next);

        for (int listener = 0; listener < 3; ++listener) {
            if (!active[listener]) continue;
            PcmBlock block{};
            while (players[listener].playback.tryPopExact(block)) {
                // Allow time for joining, codec startup and draining P2's last blocks.
                if (tick < 10) continue;
                bool complete = true;
                for (int i = 0; i < 3; ++i) {
                    const double level = amplitude(block, frequencies[i]);
                    if (i == listener || !active[i]) {
                        check(level < 0.03, "Unexpected self-echo or departed speaker");
                    } else if (level < 0.05) {
                        complete = false;
                    }
                }
                if (complete) ++matches[listener];
            }
        }
    }

    // Leave room for scheduler jitter while requiring sustained overlap.
    for (int i = 0; i < 3; ++i) {
        if (!active[i]) continue;
        std::cout << "P" << i + 1 << " received " << matches[i]
                  << " complete mixes in 50 intervals" << std::endl;
        check(matches[i] >= 35 && matches[i] <= 54, "Expected roughly one mix per 20 ms");
    }
}
}

int main() {
    const udp_test::Winsock winsock;
    const int port = udp_test::choosePort();
    RoomHost host;
    check(host.init(port) == STACK_UDP_SUCCESS, "Bind relay");
    check(host.start() == STACK_UDP_SUCCESS, "Start relay");

    std::array<Player, 3> players{};
    for (int i = 0; i < 3; ++i) {
        auto& client = players[i].client;
        check(client.init() == STACK_UDP_SUCCESS, "Initialize client");
        check(client.connectToHost("127.0.0.1", port, "P" + std::to_string(i + 1)) == STACK_UDP_SUCCESS,
              "Join local room");
    }

    runPhase(players, true);
    check(players[1].client.disconnect() == STACK_UDP_SUCCESS, "P2 leaves");
    runPhase(players, false);
}
