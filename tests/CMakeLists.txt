function(add_stack_test name)
    add_executable(${name} ${ARGN})
    target_include_directories(${name} PRIVATE "${PROJECT_SOURCE_DIR}/include")
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES TIMEOUT 10)
endfunction()

add_stack_test(stack_packet_tests packet_tests.cpp ../src/net/packet.cpp)
add_stack_test(stack_audio_queue_tests audio_queue_tests.cpp ../src/audio/audio_queue.cpp)
add_stack_test(stack_audio_mixer_tests audio_mixer_tests.cpp ../src/audio/audio_mixer.cpp)
target_link_libraries(stack_audio_mixer_tests PRIVATE Opus::Opus PortAudio::PortAudio)
add_stack_test(stack_audio_codec_tests audio_codec_tests.cpp ../src/audio/audio_codec.cpp)
target_link_libraries(stack_audio_codec_tests PRIVATE Opus::Opus PortAudio::PortAudio)

add_stack_test(stack_room_host_tests room_host_tests.cpp ../src/net/room_host.cpp ../src/net/packet.cpp)
target_link_libraries(stack_room_host_tests PRIVATE ws2_32)

# Run the real relay and three clients with in-memory capture and playback.
add_stack_test(stack_group_call_tests group_call_tests.cpp
        ../src/net/room_host.cpp ../src/net/room_client.cpp ../src/net/packet.cpp
        ../src/audio/audio_queue.cpp ../src/audio/audio_codec.cpp ../src/audio/audio_mixer.cpp)
target_link_libraries(stack_group_call_tests PRIVATE ws2_32 Opus::Opus PortAudio::PortAudio)
