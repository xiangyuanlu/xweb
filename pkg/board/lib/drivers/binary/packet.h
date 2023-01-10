#pragma once

#include <string>
#include <vector>
#include <memory>
#include <unordered_map>

#include "actions.h"
#include "field.h"
#include "packet_value.h"
using namespace std;
namespace xbrother {
    namespace binary_driver {
        class Packet {
        public:
            Packet();

            Packet(int id, const string &desc);

            ~Packet();

            int Pack(const unordered_map<string, string> &params, PacketValue *pv);

            int Unpack(const unordered_map<string, string> &params, PacketValue *pv);

            void UpdateFieldValue(const unordered_map<string, string> &params, PacketValue *pv);

            int Len();

            int DataFieldIndex();

            shared_ptr<Field> GetField(int index) const;

            shared_ptr<Field> GetField(const string &name) const;

            void AddField(const shared_ptr<Field> &field);

            void AddAction(const shared_ptr<IPacketAction> &packetaction);

            void setId(int id);

            int getId();

            void setDesc(const string &desc);

            PacketValue *CreatePacketValue();

            const std::vector<shared_ptr<Field>> &getFields() const;

            int GetFieldIndex(const string &name) const;

        private:
            int id_;
            int data_index_;
            string desc_;
            std::vector<shared_ptr<Field>> fields_;
            std::vector<shared_ptr<IPacketAction>> actions_;
        };
    } // namespace binary_driver
} // namespace xbrother
