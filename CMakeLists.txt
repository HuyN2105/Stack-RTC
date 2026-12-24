cmake_minimum_required(VERSION 4.3)
project(Stack_RTC)

set(CMAKE_CXX_STANDARD 26)

add_library(Opus::Opus STATIC IMPORTED GLOBAL
        include/net/room_client.h
        include/net/room_host.h)
add_library(PortAudio::PortAudio STATIC IMPORTED GLOBAL)

set_target_properties(Opus::Opus PROPERTIES
        IMPORTED_LOCATION
        "${CMAKE_SOURCE_DIR}/third_party/opus/lib/libopus.a"

        INTERFACE_INCLUDE_DIRECTORIES
        "${CMAKE_SOURCE_DIR}/third_party/opus/include"
)

set_target_properties(PortAudio::PortAudio PROPERTIES
        IMPORTED_LOCATION
        "${CMAKE_SOURCE_DIR}/third_party/portaudio/lib/libportaudio.a"

        INTERFACE_INCLUDE_DIRECTORIES
        "${CMAKE_SOURCE_DIR}/third_party/portaudio/include"
)

add_executable(Stack_RTC
        src/main.cpp
        src/audio/audio_device.cpp
        src/audio/audio_codec.cpp
        include/audio/audio_device.h
        include/audio/audio_codec.h
        include/utils/logger.hpp
        src/net/packet.cpp
        src/net/room_client.cpp
        src/net/room_host.cpp
        include/net/packet.h
        include/net/room_client.h
        include/net/room_host.h
        include/audio/audio_queue.h
        src/audio/audio_queue.cpp
        include/audio/audio_mixer.h
        src/audio/audio_mixer.cpp
)

enable_language(RC)
target_sources(Stack_RTC PRIVATE resources/stack.rc)
set_property(SOURCE resources/stack.rc APPEND PROPERTY
        OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/resources/stack.ico"
)

target_include_directories(Stack_RTC
        PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_link_libraries(PortAudio::PortAudio INTERFACE winmm ole32 uuid)
target_link_libraries(Stack_RTC PRIVATE Opus::Opus PortAudio::PortAudio ws2_32)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
