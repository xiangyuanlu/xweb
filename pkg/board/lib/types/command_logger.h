#ifndef XBROTHER_COMMAND_LOGGER_H
#define XBROTHER_COMMAND_LOGGER_H

#include <string>
#include <vector>
#include <list>

#include "lib/types/publisher.h"
using namespace std;
struct BoardStatus {
  string resource_id;
  string name;
  bool is_collect;
  int status;
  int error_code;
};

struct BoardTestResult {
  int id;
  int error_code;
};

struct SpotLogInfo {
  shared_ptr<xbrother::publisher::ISpotInfo> spot;
  string value;
};
struct CommandLogInfo {
  int command_id;
  int error_code;
  std::vector<string> content;
  std::vector<shared_ptr<SpotLogInfo>> spots;
};

class ICommandLogger {
  public:
    ICommandLogger() {};

    virtual ~ICommandLogger() {};

    virtual void log(const shared_ptr<CommandLogInfo> &info) = 0;

    virtual void log(const shared_ptr<CommandLogInfo> &info, const std::vector<shared_ptr<xbrother::publisher::ISpotInfo>> &spots) = 0;

    virtual void GetLogInfo(std::vector<shared_ptr<CommandLogInfo>> &logs) = 0;
};

#endif //XBROTHER_COMMAND_LOGGER_H
