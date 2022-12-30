#ifndef XBOARD_ORDER_COLLECT_H
#define XBOARD_ORDER_COLLECT_H

#include "lib/drivers/binary/flow.h"

#include "command_info.h"

using namespace std;

namespace xbrother {
    namespace equipment {
        class OrderCollect : public ICommandExecuter {
        public:
            OrderCollect(const shared_ptr<CommandInfo> &cmd_info, const shared_ptr<xbrother::binary_driver::Flow> &flow);

            ~OrderCollect() override;

            int Collect(Board &board) override;

            int Control(Board &board, const string &value) override;

            shared_ptr<xbrother::binary_driver::Flow> GetFlow();
        private:
            shared_ptr<xbrother::binary_driver::Flow> flow_;
            std::weak_ptr <CommandInfo> cmd_;
        };
    } //namespace equipment
} // namespace xbrother

#endif //XBOARD_ORDER_COLLECT_H
