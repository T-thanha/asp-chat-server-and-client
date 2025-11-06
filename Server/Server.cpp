#include "Server.h"

int main() {
    if (!server.startServer()) {
        return -1;
    }

    // รัน Run Loop
    dispatch_main(); // ใช้สำหรับ macOS เพื่อให้โปรแกรมรอเหตุการณ์
    return 0;
}