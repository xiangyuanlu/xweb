#include "action.h"

#include "node_actions.h"
#include "packet_actions.h"
#include "version.h"

using namespace xbrother::action;

string GetActionVersion() {
    return version;
}

INodeAction *CreateNodeAction(const string &name, const std::vector<string> &params, const xbrother::IHandle &handle) {
    if (name == "SendAction") {
        auto a = new SendAction();
        a->setTransfer(handle.GetTransferHandle());
        return a;
    }
    if (name == "RecvAction") {
        auto ra = new RecvAction();
        ra->setTransfer(handle.GetTransferHandle());
        return ra;
    }
    if (name == "SendExAction") {
        auto sea = new SendExAction();
        sea->setTransfer(handle.GetTransferHandle());
        sea->init(params);
        return sea;
    }
    if (name == "RecvExAction") {
        auto rea = new RecvExAction();
        rea->setTransfer(handle.GetTransferHandle());
        rea->init(params);
        return rea;
    }
    return nullptr;
}

IPacketAction *CreatePacketAction(const string &name, const std::vector<string> &params) {
    if (name == "CheckAction") {
        auto ca = new CheckAction(params);
        return ca;
    }
    if (name == "UpdateFieldAction") {
        auto ufa = new UpdateFieldAction(params);
        return ufa;
    }
    if (name == "LenAction") {
        auto la = new LenAction(params);
        return la;
    }
    if (name == "ValidateAction") {
        auto va = new ValidateAction(params);
        return va;
    }
    return nullptr;
}
