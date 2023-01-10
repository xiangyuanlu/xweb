#ifndef MODBUS_AGENT_H
#define MODBUS_AGENT_H

#include <string>
#include <vector>
#include <list>

#include "lib/types/publisher.h"
#include "lib/types/command_logger.h"
using namespace std;
namespace xbrother {
class IAgent {
  public:
    IAgent() {};

    virtual ~IAgent() {};

    virtual bool Start() = 0;

    virtual bool Stop() = 0;

    virtual void Update(const string &resourceID) = 0;

    virtual void Delete(const string &resourceID) = 0;

    virtual int Control(const string &board_resourceID, const string &spot_resourceID, const string &value) = 0;

    virtual int GetSpots(const string &board_resourceID,
                         list<shared_ptr<xbrother::publisher::ISpotInfo>> &read_spots,
                         list<shared_ptr<xbrother::publisher::ISpotInfo>> &write_spots) = 0;

    virtual int Debug(const string &board_resourceID, const string &debug_id, std::vector<shared_ptr<CommandLogInfo>> &logs) = 0;

    virtual int Test(const string &board_resourceID, list<shared_ptr<BoardTestResult>> &res) = 0;

    virtual int ChangeCollectStatus(const string &board_resourceID, bool is_collect) = 0;

    virtual int GetStatus(const string &board_resourceID, shared_ptr<BoardStatus> &info) = 0;

    virtual int
    PrivateOperate(const string &board_resourceID, bool is_extend, const string &operate_func, const string &params, string &res) {
      return 0;
    };
};
} // namespace xbrother

#endif //MODBUS_AGENT_H
