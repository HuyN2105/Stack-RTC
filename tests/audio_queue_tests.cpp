#include <array>
#include <numeric>

#include "audio/audio_queue.h"
#include "test_check.h"

int main() {
    AudioQueue queue;
    std::array<float, 4> output{9, 9, 9, 9};
    check(queue.popInto(output) == 0 && output == std::array<float, 4>{},
          "An empty queue should output silence");
    check(queue.tryPush(std::array{1.0f, 2.0f}), "Enqueue partial block");
    check(!queue.tryPopExact(output) && queue.availableSamples() == 2,
          "An incomplete exact read must keep its samples");
    check(queue.tryPush(std::array{3.0f, 4.0f}), "Finish the block");
    check(queue.tryPopExact(output) && output == std::array{1.0f, 2.0f, 3.0f, 4.0f},
          "Exact reads should preserve sample order");
    check(queue.tryPush(std::array{5.0f, 6.0f}), "Enqueue another partial block");
    check(queue.popInto(output) == 2 && output == std::array{5.0f, 6.0f, 0.0f, 0.0f},
          "Partial playback should fill only the missing samples with silence");

    // Exercise wraparound after advancing both cursors above.
    std::array<float, 8192> block{};
    std::iota(block.begin(), block.end(), 1.0f);
    check(queue.tryPush(block), "The entire ring buffer should be usable");
    check(!queue.tryPush(std::array{0.0f}) && queue.availableSamples() == block.size(),
          "An overflow should preserve the queued data");
    std::array<float, block.size()> result{};
    check(queue.tryPopExact(result) && result == block && queue.availableSamples() == 0,
          "A wrapped read should return the original samples in order");
}
