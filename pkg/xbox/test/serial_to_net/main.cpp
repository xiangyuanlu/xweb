#include <fcntl.h>
#include <thread>
#include <regex>
#include <sys/file.h>
#include <unistd.h>
#include <string>
#include <malloc.h>
#include <map>
#include <iostream>
#include <mutex>
#include "common/serial_to_net.h"
using namespace std;


int main(int argc, char **argv) {
    SerialToNet serialToNet;
    serialToNet.SetTcpServerParam(8001, 5);
    serialToNet.SetComParam("/dev/ttyS3", 9600, 0, 8, 1, 0, 1000);
    serialToNet.Start();

    while(true);

    return 1;
}
