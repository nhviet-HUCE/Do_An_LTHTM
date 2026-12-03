#include <iostream>
#include "ftpcli.h"

#if defined(_WIN32) && defined(_MSC_VER)
#pragma comment(lib, "ws2_32.lib")  
#endif

using namespace std;

int main()
{
    FTPCLI app;
    app.run();
    return 0;
}
