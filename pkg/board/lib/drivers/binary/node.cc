#include "node.h"

namespace xbrother {
    namespace binary_driver {
        Node::Node() :
                id_(0),
                type_(NodeType::sendnode),
                exp_len_(0),
                error_code_(0),
                value_(nullptr) {

        }

        Node::Node(const Node &n) {
            id_ = n.id_;
            type_ = n.type_;
            exp_len_ = n.exp_len_;
            actions_.assign(n.actions_.begin(), n.actions_.end());
            packet_ = n.packet_;
            value_ = packet_->CreatePacketValue();
            error_code_ = 0;
        }

        Node::~Node() {
            actions_.clear();
            actions_.shrink_to_fit();
            if (value_ != nullptr) {
                delete value_;
            }
        }

        int Node::DoActions() {
            for (auto &i: actions_) {
                error_code_ = i->Do(*this);
                if (error_code_ != 0)
                    return error_code_;
            }
            return 0;
        }

        int Node::Pack() {
            int res = 0;
            if (value_->empty() || value_->DynamicPacket()) {
                res = packet_->Pack(params_, value_);
                if (res != 0)
                    return res;
                if (!value_->DynamicPacket()) {
                    //静态包清空多余的内存
                    value_->ResetFieldValue();
                }
            }

            return res;
        }

        int Node::Unpack() {
            error_code_ = packet_->Unpack(params_, value_);
            return error_code_;
        }

        int Node::GetPackValue(byte *buf, int len) {
            return value_->GetPacketValue(buf, len);
        }

        int Node::GetPackValue(std::vector<byte> &buf) {
            return value_->GetPacketValue(buf);
        }

        void Node::SetPackValue(const std::vector<byte> &buf) {
            value_->SetPacketValue(buf);
        }

        void Node::AddPackValue(const std::vector<byte> &buf) {
            value_->AddPacketValue(buf);
        }

        int Node::GetData(std::vector<byte> &buf) {
            if (packet_->DataFieldIndex() < 0) {
                return 0;
            }
            std::vector<byte> value;
            value_->GetFieldValue(packet_->DataFieldIndex(), value);
            buf.insert(buf.end(), value.begin(), value.end());
            return value.size();
        }

        shared_ptr<Node> Node::Clone() {
            return make_shared<Node>(*this);
        }

        void Node::setId(int id) {
            id_ = id;
        }

        void Node::setType(NodeType type) {
            type_ = type;
        }

        void Node::setPacket(const shared_ptr<Packet> &packet) {
            packet_ = packet;
            if (packet_ != nullptr) {
                value_ = packet_->CreatePacketValue();
            }
        }

        const unordered_map<string, string> &Node::getParams() const {
            return params_;
        }

        void Node::setParams(const unordered_map<string, string> &params) {
            params_ = params;
        }

        void Node::AddAction(const shared_ptr<INodeAction> &action) {
            actions_.push_back(action);
        }

        void Node::AddParam(const string &k, const string &v) {
            params_[k] = v;
        }

        int Node::getExpLen() const {
            if (exp_len_ > 0) {
                return exp_len_;
            }
            int len = 0;
            int index = 0;
            for (auto &item : packet_->getFields()) {
                if (item->GetLen() < 1) {
                    if (value_->GetFieldValueLen(index) < 0)
                        return len;
                    len += (value_->GetFieldValueLen(index));
                } else {
                    len += item->GetLen();
                }
                index++;
            }
            return len;
        }

        void Node::setExpLen(int expLen) {
            exp_len_ = expLen;
        }

        int Node::getErrorCode() const {
            return error_code_;
        }

        void Node::setErrorCode(int errorCode) {
            error_code_ = errorCode;
        }

        PacketValue *Node::getValue() const {
            return value_;
        }

        void Node::ClearPackValue() {
            value_->clear();
        }

        void Node::InitPacketValue() {
            packet_->UpdateFieldValue(params_, value_);
        }

        const shared_ptr<Packet> &Node::getPacket() const {
            return packet_;
        }

        NodeType Node::getType() const {
            return type_;
        }

        string Node::GetType() const {
            if (type_ == xbrother::binary_driver::NodeType::sendnode) {
                return "send";
            } else if (type_ == xbrother::binary_driver::NodeType::recvnode) {
                return "recv";
            }
            return "";
        }

        int Node::getId() const {
            return id_;
        }

    } // namespace binary_driver
} // namespace xbrother