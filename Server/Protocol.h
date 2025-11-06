#include <iostream>
#include "struct.h"

struct PFunction
{
    void (*PROC)(char *buffer, int Socket);
};

class PWorker {
public:
    PFunction P_FUNCTION[256];
    int mWorkerFunctionSize[256];

    PWorker();

    static void P_TEST_RECV(char *buffer, int Socket);
};
extern PWorker mWorker;