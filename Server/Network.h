#include <iostream>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <dispatch/dispatch.h>
#include <cstring>
#include "Protocol.h"

#define SERVER_PORT 8080
#define BUFFER_SIZE 4096



class NetworkServer {
private:
    int serverSocket;
    std::vector<int> arrClients;
    dispatch_queue_t serverQueue;

public:
    NetworkServer() : serverSocket(-1) {}

    bool startServer() ;

    void setupGCDSource();

    void handleClient(int clientSocket) ;

    void relayData(int clientSocket, char* buffer, int size) ;

    ~NetworkServer() {
        if (serverSocket >= 0) {
            close(serverSocket);
        }
    }
};
extern NetworkServer server;