#ifndef ACTIONS_NODE_ACTIONS_H
#define ACTIONS_NODE_ACTIONS_H

#include <string>
#include <memory>
#include <unordered_map>
#include <vector>

#include "lib/drivers/binary/actions.h"
#include "lib/drivers/binary/node.h"
#include "transfer/transfer.h"

using namespace std;
using namespace xbrother::binary_driver;

namespace xbrother {
    namespace action {
        class SendAction : public INodeAction {
        public:
            SendAction();

            int Do(Node &node) override;

            const shared_ptr<transfer::ITransfer> &getTransfer() const;

            void setTransfer(const shared_ptr<transfer::ITransfer> &transfer);

        private:
            shared_ptr<xbrother::transfer::ITransfer> transfer_;
        };

// 转换（跳过首尾字节）,
        class SendExAction : public INodeAction {
        public:
            SendExAction();

            bool init(const std::vector<string> &params);

            int Do(Node &node) override;

            const shared_ptr<transfer::ITransfer> &getTransfer() const;

            void setTransfer(const shared_ptr<transfer::ITransfer> &transfer);

        protected:
            void process_escape(std::vector<unsigned char> &buf);

        private:
            bool escape_flag_;
            bool flush_flag_;
            unsigned char escape_character_;
            int escape_start_;
            int escape_end_;
            unordered_map<unsigned char, unsigned char> transmitted_byte_;
            shared_ptr<xbrother::transfer::ITransfer> transfer_;
        };

        class RecvAction : public INodeAction {
        public:
            RecvAction();

            int Do(Node &node) override;

            const shared_ptr<transfer::ITransfer> &getTransfer() const;

            void setTransfer(const shared_ptr<transfer::ITransfer> &transfer);

        private:
            shared_ptr<xbrother::transfer::ITransfer> transfer_;
        };

        class RecvExAction : public INodeAction {
        public:
            RecvExAction();

            bool init(const std::vector<string> &params);

            int Do(Node &node) override;

            const shared_ptr<transfer::ITransfer> &getTransfer() const;

            void setTransfer(const shared_ptr<transfer::ITransfer> &transfer);

        private:
            bool escape_flag_;
            int escape_start_;
            int escape_end_;
            unsigned char escape_character_;
            unordered_map<unsigned char, unsigned char> transmitted_byte_;
            shared_ptr<xbrother::transfer::ITransfer> transfer_;
        };
    } // namespace action
} // namespace xbrother

#endif //ACTIONS_NODE_ACTIONS_H
