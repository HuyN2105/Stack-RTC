//
// Created by HuyN on 12/17/2026.
//

#ifndef STACK_RTC_ROOM_CLIENT_H
#define STACK_RTC_ROOM_CLIENT_H

#ifndef STACK_ROOM_PORT
#define STACK_ROOM_PORT 43872
#endif

#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
#include <vector>
#include <thread>

class RoomClient {
public:
    RoomClient();
    ~RoomClient();

    int init(int port = STACK_ROOM_PORT);

    // std::vector<sockaddr_in> searchForHosts(int timeoutMs = 5000);
    void connectToHost(const std::string& hostAddress, int port);
    void disconnect();
    void sendMessage(const std::string& message);

private:
    char * clientName = nullptr;
    sockaddr_in serverAddress = {};
    SOCKET ClientSocket = INVALID_SOCKET;
};
#endif //STACK_RTC_ROOM_CLIENT_H
