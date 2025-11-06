
#include <string>
struct Protocol
{
    int ProtocolID;
    int DataSize; // Size of Data
    char Data[4096]; // Data
};

struct Test
{
    std::string Name;
    std::string Message;
};
