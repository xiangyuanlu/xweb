#include "packet.h"

#include "lib/types/error_code.h"
#include "common/log.h"

namespace xbrother {
    namespace binary_driver {
        Packet::Packet() :
                data_index_(-1),
                id_(-1) {

        }

        Packet::Packet(int id, const string &desc) :
                data_index_(-1),
                id_(id),
                desc_(desc) {

        }

        Packet::~Packet() {
            fields_.clear();
            fields_.shrink_to_fit();

            actions_.clear();
            actions_.shrink_to_fit();
        }

        int Packet::Pack(const unordered_map<string, string> &params, PacketValue *pv) {
            std::vector<byte> value;
            int ret = SUCCESS_X;
            //优先处理固定值 TODO 是否考虑使用PacketAction处理
            for (unsigned int i = 0; i < fields_.size(); i++) {
                switch (fields_[i]->GetFieldSource()) {
                    case FieldSource::protocolfile:
                    case FieldSource::templatefile:
                    case FieldSource::userinput:
                        value.clear();
                        fields_[i]->GetDefault(value);
                        pv->SetFieldValue(i, value);
                        break;
                    case FieldSource::flow:
                        if (params.find(fields_[i]->GetName()) == params.end()) {
                            break;
                        }
                        if (!params.at(fields_[i]->GetName()).empty()) {
                            value.clear();
                            fields_[i]->Encode(params.at(fields_[i]->GetName()), value);
                            pv->SetFieldValue(i, value);
                        }
                        break;
                }
            }
            //Update value
            pv->UpdatePacketValue();
            for (auto i = actions_.begin(); i != actions_.end(); i++) {
                ret = (*i)->Do(*this, params, pv);
                if (ret != SUCCESS_X)
                    return ret;
            }
            return ret;
        }

        int Packet::Unpack(const unordered_map<string, string> &params, PacketValue *pv) {
            int ret = SUCCESS_X;
            for (auto i = actions_.begin(); i != actions_.end(); i++) {
                ret = (*i)->Do(*this, params, pv);
                if (ret != SUCCESS_X)
                    return ret;
            }
            return ret;
        }

        void Packet::UpdateFieldValue(const unordered_map<string, string> &params, PacketValue *pv) {
            std::vector<byte> value;
            int index = 0;
            for (auto &item:fields_) {
                if (item->GetFieldSource() != FieldSource::flow) {
                    index++;
                    continue;
                }
                if (params.find(item->GetName()) != params.end()) {
                    value.clear();
                    item->Encode(params.at(item->GetName()), value);
                    pv->SetFieldValue(index, value);
                }
                index++;
            }
        }

        int Packet::Len() {
            int sum = 0;
            for (unsigned int i = 0; i < fields_.size(); i++) {
                if (fields_[i]->GetLen() <= 0) {
                    return -1;
                }
                sum += fields_[i]->GetLen();
            }
            return sum;
        }

        int Packet::DataFieldIndex() {
            return data_index_;
        }

        int Packet::getId() {
            return id_;
        }

        void Packet::AddField(const shared_ptr<Field> &field) {
            if (field == nullptr) {
                return;
            }
            fields_.push_back(field);
            if (field->GetName() == DATAFIELD) {
                data_index_ = fields_.size() - 1;
            }
        }

        void Packet::AddAction(const shared_ptr<IPacketAction> &packetaction) {
            if (packetaction == nullptr) {
                return;
            }

            actions_.push_back(packetaction);
        }

        PacketValue *Packet::CreatePacketValue() {
            auto pv = new PacketValue(fields_.size());
            for (unsigned int i = 0; i < fields_.size(); i++) {
                if (fields_[i]->GetLen() < 0) {
                    pv->AddAutoLenField(i);
                }
            }
            return pv;
        }

        void Packet::setId(int id) {
            id_ = id;
        }

        void Packet::setDesc(const string &desc) {
            desc_ = desc;
        }

        const std::vector<shared_ptr<Field>> &Packet::getFields() const {
            return fields_;
        }

        int Packet::GetFieldIndex(const string &name) const {
            for (unsigned int i = 0; i < fields_.size(); i++) {
                if (fields_[i]->GetName() == name)
                    return i;
            }
            return -1;
        }

        shared_ptr<Field> Packet::GetField(int index) const {
            if ((unsigned int)index < 0 || (unsigned int)index >= fields_.size())
                return nullptr;
            return fields_[index];
        }

        shared_ptr<Field> Packet::GetField(const string &name) const {
            for (auto &item:fields_) {
                if (item->GetName() == name)
                    return item;
            }
            return nullptr;
        }

    } // namespace binary_driver
} // namespace xbrother
