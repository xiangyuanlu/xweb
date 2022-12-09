#ifndef MODBUS_COLLECT_HANDLE_H
#define MODBUS_COLLECT_HANDLE_H

#include <memory>

#include "transfer/transfer.h"

namespace xbrother {
    class IHandle {
    public:
        IHandle() {};

        virtual ~IHandle() {};

        virtual const shared_ptr<xbrother::transfer::ITransfer> &GetTransferHandle() const = 0;
    };
}

#endif //MODBUS_COLLECT_HANDLE_H
