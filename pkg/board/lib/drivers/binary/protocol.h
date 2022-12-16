#pragma once

#include <memory>
#include <string>
#include <vector>
#include <unordered_map>

#include "field.h"
#include "packet.h"
#include "flow.h"
#include "lib/equipment/board/collect_handle.h"
using namespace std;
namespace xbrother {
    namespace binary_driver {
        class Protocol {
        public:
            shared_ptr<Flow> CreateFlow(const string &id);

            shared_ptr<Field> GetField(const string &name);

            shared_ptr<Packet> GetPacket(int id);

            void setName(const string &name);

            void setDesc(const string &desc);

            void setPrivate(const string &v);

            const unordered_map<string, string> &getParams() const;

            void setParams(const unordered_map<string, string> &params);

            void AddParams(const unordered_map<string, string> &params);

            void AddParams(const string &k, const string &v);

            void AddField(const shared_ptr<Field> &field);

            void AddPacket(const shared_ptr<Packet> &packet);

            void AddFlow(const shared_ptr<Flow> &flow);

            bool GetParam(const string &key, string &v);

            const string &getName() const;

        private:
            string name_;
            string desc_;
            string private_;
            unordered_map<string, string> params_;
            std::vector<shared_ptr<Field>> fields_;
            std::vector<shared_ptr<Packet>> packets_;
            std::vector<shared_ptr<Flow>> flows_;
        };

        bool CreateProtocol(const string &name, const unordered_map<string, string> &params,
                            const unordered_map<string, string> &templateParams, const IHandle &handle, Protocol &pro);
    } // namespace binary_driver
} // namespace xbrother
