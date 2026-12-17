//
// Created by HuyN on 12/17/2026.
//

#ifndef STACK_RTC_ROOM_HOST_H
#define STACK_RTC_ROOM_HOST_H

// Error codes
#define STACK_UDP_SUCCESS 0
#define STACK_UDP_SOCKET_ERROR (-1)
#define STACK_UDP_BIND_ERROR (-2)
#define STACK_UDP_WINSOCK_ERROR (-3)

#ifndef STACK_ROOM_PORT
#define STACK_ROOM_PORT 43872
#endif

#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
#include <vector>
#include <thread>

class RoomHost {
public:
    RoomHost() = default;
    ~RoomHost();

    int init(int port = STACK_ROOM_PORT);

    int start();
    int sendMessage(const std::string& message);
    int stop();
private:
    char * roomName = nullptr;
    char * clientName = nullptr;
    sockaddr_in serverAddress = {};
    SOCKET ServerSocket = INVALID_SOCKET;

    void handleClientConnection(SOCKET clientSocket);
    void broadcastMessage(const std::string& message);

    static bool sameEndpoint(const sockaddr_in& a, const sockaddr_in& b);
};

#endif //STACK_RTC_ROOM_HOST_H
