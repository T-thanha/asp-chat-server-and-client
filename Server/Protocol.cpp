#include "Protocol.h"
#include <unistd.h>

PWorker mWorker;

PWorker::PWorker() {
    P_FUNCTION[0].PROC = P_TEST_RECV;
    mWorkerFunctionSize[0] = sizeof(Test);
}

void PWorker::P_TEST_RECV(char *buffer, int Socket) {
    Test* test = (Test*)buffer;
}