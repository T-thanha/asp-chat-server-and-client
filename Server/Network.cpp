#include "Network.h"
#include <string>

NetworkServer server;

bool NetworkServer::startServer() {
        // สร้าง socket
        serverSocket = socket(AF_INET, SOCK_STREAM, 0);
        if (serverSocket < 0) {
            std::cerr << "Error: Could not create socket." << std::endl;
            return false;
        }

        // ตั้งค่า socket
        int opt = 1;
        setsockopt(serverSocket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

        // การ bind
        sockaddr_in serverAddr;
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_port = htons(SERVER_PORT);
        serverAddr.sin_addr.s_addr = INADDR_ANY;

        if (bind(serverSocket, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
            std::cerr << "Error: Could not bind socket." << std::endl;
            close(serverSocket);
            return false;
        }

        // ตั้งค่าให้ socket เป็น Non-blocking
        fcntl(serverSocket, F_SETFL, O_NONBLOCK);

        // เริ่มการเชื่อมต่อ
        if (listen(serverSocket, 10) < 0) {
            std::cerr << "Error: Could not listen on socket." << std::endl;
            close(serverSocket);
            return false;
        }

        std::cout << "Server started and listening on port " << SERVER_PORT << "..." << std::endl;

        // จัดการการเชื่อมต่อใหม่
        setupGCDSource();

        return true;
    }

void NetworkServer::setupGCDSource() {
    serverQueue = dispatch_queue_create("serverQueue", NULL);

    dispatch_source_t acceptSource = dispatch_source_create(DISPATCH_SOURCE_TYPE_READ, serverSocket, 0, serverQueue);
    if (!acceptSource) {
        std::cerr << "Error: Could not create dispatch source." << std::endl;
        close(serverSocket);
        return;
    }

    // Callback าหรับการเชื่อมต่อใหม่
    dispatch_source_set_event_handler(acceptSource, ^{
        sockaddr_in clientAddr;
        socklen_t clientLen = sizeof(clientAddr);
        int clientSocket = accept(serverSocket, (struct sockaddr*)&clientAddr, &clientLen);
        if (clientSocket >= 0) {
            std::cout << "New client connected." << std::endl;
            arrClients.push_back(clientSocket);
            handleClient(clientSocket);
        } else {
            std::cerr << "Error: Failed to accept connection." << std::endl;
        }
    });

    // Callback สำหรับการปิดการเชื่อมต่อ
    dispatch_source_set_cancel_handler(acceptSource, ^{
        std::cout << "Server socket closed." << std::endl;
        close(serverSocket);
    });

    dispatch_resume(acceptSource);
}

void NetworkServer::handleClient(int clientSocket) {
        dispatch_source_t clientSource = dispatch_source_create(DISPATCH_SOURCE_TYPE_READ, clientSocket, 0, serverQueue);
        if (!clientSource) {
            std::cerr << "Error: Could not create dispatch source for client." << std::endl;
            close(clientSocket);
            return;
        }

        // ตั้ง Callback สำหรับการอ่านข้อมูลจาก client
        dispatch_source_set_event_handler(clientSource, ^{
            char buffer[BUFFER_SIZE];
            ssize_t bytesRead = read(clientSocket, buffer, BUFFER_SIZE);
            if (bytesRead > 0) {
                buffer[bytesRead] = '\0';
                Protocol* protocol = (Protocol*)buffer;

                // แยกการทำงานของ protocol ต่างๆ
                mWorker.P_FUNCTION[protocol->ProtocolID].PROC(protocol->Data, clientSocket);
                relayData(clientSocket, protocol->Data, protocol->DataSize);
            } else if (bytesRead == 0) {
                std::cout << "Client disconnected." << std::endl;
                dispatch_source_cancel(clientSource);
            } else {
                std::cerr << "Error reading from client." << std::endl;
                dispatch_source_cancel(clientSource);
            }
        });

        // ตั้ง Callback สำหรับการปิด client
        dispatch_source_set_cancel_handler(clientSource, ^{
            std::cout << "Closing client socket." << std::endl;
            arrClients.erase(std::remove(arrClients.begin(), arrClients.end(), clientSocket), arrClients.end());
            close(clientSocket);
        });

        // เริ่มต้น GCD Source สำหรับ client
        dispatch_resume(clientSource);
    }

void NetworkServer::relayData(int clientSocket, char* buffer, int size) {
    dispatch_queue_t queue = dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT, 0);
    dispatch_async(queue, ^{
        for (int client : arrClients) {
            std::cout << clientSocket << ":" << client << std::endl;
            if (client != clientSocket) {
                Test* test = (Test*)buffer;
                std::string data = "Name : " + test->Name + " Message : " + test->Message;
                write(client, data.c_str(), data.size());
            }
        }
    });
}