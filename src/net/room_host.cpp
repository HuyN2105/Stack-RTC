//
// Created by HuyN on 12/17/2026.
//

#include "net/room_host.h"

#include <iostream>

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
    serverAddress.sin_port = htonl(port);

    return STACK_UDP_SUCCESS;
}

RoomHost::~RoomHost() {
    closesocket(UDPSocket);
    WSACleanup();
}

bool RoomHost::sameEndpoint(const sockaddr_in &a, const sockaddr_in &b) {
    return  a.sin_addr.s_addr == b.sin_addr.s_addr &&
            a.sin_port == b.sin_port;
}