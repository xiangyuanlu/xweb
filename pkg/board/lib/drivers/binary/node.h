#pragma once

#include <vector>
#include <memory>
#include <unordered_map>

#include "field.h"
#include "actions.h"
#include "packet.h"
using namespace std;
namespace xbrother {
    namespace binary_driver {
        enum NodeType {
            sendnode = 1, recvnode, selectornode
        };

        class Node {
        public:
            Node();

            Node(const Node &n);

            ~Node();

            int DoActions();

            int Pack();

            int Unpack();

            shared_ptr<Node> Clone();

            int GetPackValue(byte *buf, int len);

            int GetPackValue(std::vector<byte> &buf);

            void SetPackValue(const std::vector<byte> &buf);

            void AddPackValue(const std::vector<byte> &buf);

            void ClearPackValue();

            int GetData(std::vector<byte> &buf);

            void setId(int id);

            int getId() const;

            void setType(NodeType type);

            NodeType getType() const;

            string GetType() const;

            void setPacket(const shared_ptr<Packet> &packet);

            const shared_ptr<Packet> &getPacket() const;

            const unordered_map<string, string> &getParams() const;

            void setParams(const unordered_map<string, string> &params);

            void AddParam(const string &k, const string &v);

            void AddAction(const shared_ptr<INodeAction> &action);

            /**
            初始化数据包，填充数据包中来至与流程的默认值。
            执行之前，先通过AddParam设置流程中的默认值

            @return  无
            @see/@sa
            @remark  备注
            */
            void InitPacketValue();

            int getExpLen() const;

            void setExpLen(int expLen);

            int getErrorCode() const;

            void setErrorCode(int errorCode);

            PacketValue *getValue() const;

        private:
            int id_;
            NodeType type_;
            int exp_len_;
            int error_code_;
            PacketValue *value_;
            shared_ptr<Packet> packet_;
            std::vector<shared_ptr<INodeAction>> actions_;
            unordered_map<string, string> params_;
        };
    } // namespace binary_driver
} // namespace xbrother
