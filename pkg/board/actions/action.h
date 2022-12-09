#ifndef ACTIONS_ACTION_H
#define ACTIONS_ACTION_H

#include <string>
#include <vector>

#include "lib/drivers/binary/actions.h"
#include "lib/equipment/board/collect_handle.h"

using namespace std;
using namespace xbrother::binary_driver;

string GetActionVersion();

INodeAction *CreateNodeAction(const string &name, const std::vector<string> &params, const xbrother::IHandle &handle);

IPacketAction *CreatePacketAction(const string &name, const std::vector<string> &params);

#endif //ACTIONS_ACTION_H
