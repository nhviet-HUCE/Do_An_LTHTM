#include <iostream>
#include "ftpcli.h"

#ifdef _WIN32
#pragma comment(lib, "ws2_32.lib")
#endif

using namespace std;

int main()
{
    FTPCLI app;
    app.run();
    return 0;
}
