#include <iostream>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>
#include <dispatch/dispatch.h>

#define SERVER_PORT 8080
#define SERVER_IP "127.0.0.1"
#define BUFFER_SIZE 4096

struct Protocol
{
    int ProtocolID;
    int DataSize; // Size of Data
    char Data[BUFFER_SIZE - sizeof(int) * 2]; // Data
};

struct func_arg
{
    std::string Name;
    std::string Message;
};


class NetworkClient {
private:
    int clientSocket;
    dispatch_queue_t socketQueue;

public:
    int bufferSize;
    char* buffer;

    NetworkClient() : clientSocket(-1), buffer(nullptr), bufferSize(0) {}

    void allocateBuffer(int size) {
        if (buffer) {
            delete[] buffer;
        }
        buffer = new char[size];
        bufferSize = size;
    }

    bool connectToServer() {
        // สร้าง socket
        clientSocket = socket(AF_INET, SOCK_STREAM, 0);
        if (clientSocket < 0) {
            std::cerr << "Error: Could not create socket." << std::endl;
            return false;
        }

        // ตั้งค่าให้ socket เป็น Non-blocking
        fcntl(clientSocket, F_SETFL, O_NONBLOCK);

        // ตั้งค่าการเชื่อมต่อไปยังเซิร์ฟเวอร์
        sockaddr_in serverAddr;
        serverAddr.sin_family = AF_INET;
        serverAddr.sin_port = htons(SERVER_PORT);
        inet_pton(AF_INET, SERVER_IP, &serverAddr.sin_addr);

        // เชื่อมต่อไปยังเซิร์ฟเวอร์
        if (connect(clientSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
            if (errno != EINPROGRESS) {
                std::cerr << "Error: Connection failed." << std::endl;
                close(clientSocket);
                return false;
            }
        }

        std::cout << "Connecting to server..." << std::endl;


        setupGCDSource();

        return true;
    }

    void setupGCDSource() {
        socketQueue = dispatch_queue_create("socketQueue", NULL);

        dispatch_source_t source = dispatch_source_create(DISPATCH_SOURCE_TYPE_READ, clientSocket, 0, socketQueue);
        if (!source) {
            std::cerr << "Error: Could not create dispatch source." << std::endl;
            close(clientSocket);
            return;
        }

        // Callback อ่านข้อมูล
        dispatch_source_set_event_handler(source, ^{
            char buffer[BUFFER_SIZE];
            ssize_t bytesRead = read(clientSocket, buffer, BUFFER_SIZE - 1);
            if (bytesRead > 0) {
                buffer[bytesRead] = '\0';
                std::cout << buffer << std::endl;
            } else if (bytesRead == 0) {
                std::cout << "Server disconnected." << std::endl;
                dispatch_source_cancel(source);
                close(clientSocket);
            } else {
                std::cerr << "Error reading from socket." << std::endl;
                dispatch_source_cancel(source);
                close(clientSocket);
            }
        });

        // Callback ปิดการเชื่อมต่อ
        dispatch_source_set_cancel_handler(source, ^{
            std::cout << "Socket closed." << std::endl;
            close(clientSocket);
        });

        // เริ่มต้น GCD Source
        dispatch_resume(source);
    }

    void sendMessage(const char* message) {
        write(clientSocket, message, strlen(message));
    }

    void sendStruct(){
        write(clientSocket, buffer, bufferSize);
    }

    ~NetworkClient() {
        if (clientSocket >= 0) {
            close(clientSocket);
        }
    }
};

int main(int argc, const char * argv[]) {
    NetworkClient client;
    if (!client.connectToServer()) {
        return -1;
    }
    // data for test
    client.allocateBuffer(sizeof(Protocol));
    Protocol test;
    test.ProtocolID = 0;
    func_arg args;
    args.Name = argv[1];
    while (true)
    {
        // ส่ง Data ไปยังเซิร์ฟเวอร์ ทุกๆ 1 วินาที
        std::cin >> args.Message;
        memcpy(test.Data, &args, sizeof(func_arg));
        test.DataSize = sizeof(func_arg);
        client.bufferSize = sizeof(Protocol);
        memcpy(client.buffer, &test, sizeof(Protocol));
        client.sendStruct();
        sleep(1);
    }
    



    // รัน Run Loop
    dispatch_main(); // ใช้สำหรับ macOS เพื่อให้โปรแกรมรอเหตุการณ์
    return 0;
}