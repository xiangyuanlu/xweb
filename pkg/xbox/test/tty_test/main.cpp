#include <fcntl.h>
#include <thread>
#include <regex>
#include <sys/file.h>
#include <unistd.h>
#include <string>
#include <malloc.h>
#include <map>
#include <iostream>
#include "common/json_config.h"
#include "common/log.h"
#include "common/string.h"
#include "common/transfer.h"
#include "common/tty.h"
using namespace std;

int main(int argc, char **argv) {
    Tty::GenTtysToComMap("./config_sys_com.json");

    return 0;
}