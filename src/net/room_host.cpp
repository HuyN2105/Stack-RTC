//
// Created by HuyN on 12/17/2026.
//

#include "net/room_host.h"

#include <iostream>

int RoomHost::init(const int port) {
    WSADATA winsock{};
    const int startupError = WSAStartup(MAKEWORD(2, 2), &winsock);
    if (startupError != 0) {
        std::cerr << "Failed to initialize Winsock" << std::endl;
        return STACK_UDP_WINSOCK_ERROR;
    }

    ServerSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (ServerSocket == INVALID_SOCKET) {
        WSACleanup();
        return STACK_UDP_SOCKET_ERROR;
    }

    serverAddress.sin_family = AF_INET;
    serverAddress.sin_addr.s_addr = INADDR_ANY;
    serverAddress.sin_port = htonl(port);

    return STACK_UDP_SUCCESS;
}

RoomHost::~RoomHost() {
    closesocket(ServerSocket);
    WSACleanup();
}

bool RoomHost::sameEndpoint(const sockaddr_in &a, const sockaddr_in &b) {
    return  a.sin_addr.s_addr == b.sin_addr.s_addr &&
            a.sin_port == b.sin_port;
}