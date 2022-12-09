#include "protocol.h"

#include "lib/util/x_split.h"
#include "protocol/protocol.h"
#include "actions/action.h"

namespace xbrother {
    namespace binary_driver {
        shared_ptr<Field> Protocol::GetField(const string &name) {
            for (auto i : fields_) {
                if (name == i->GetName()) {
                    return i;
                }
            }
            return nullptr;
        }

        shared_ptr<Packet> Protocol::GetPacket(int id) {
            for (auto i : packets_) {
                if (i->getId() == id)
                    return i;
            }
            return nullptr;
        }

        void Protocol::setName(const string &name) {
            name_ = name;
        }

        void Protocol::setDesc(const string &desc) {
            desc_ = desc;
        }

        void Protocol::setPrivate(const string &v) {
            private_ = v;
        }

        const unordered_map<string, string> &Protocol::getParams() const {
            return params_;
        }

        void Protocol::setParams(const unordered_map<string, string> &params) {
            params_ = params;
        }

        void Protocol::AddParams(const unordered_map<string, string> &params) {
            params_.insert(params.begin(), params.end());
        }

        void Protocol::AddParams(const string &k, const string &v) {
            params_[k] = v;
        }

        void Protocol::AddField(const shared_ptr<Field> &field) {
            fields_.push_back(field);
        }

        void Protocol::AddPacket(const shared_ptr<Packet> &packet) {
            packets_.push_back(packet);
        }

        void Protocol::AddFlow(const shared_ptr<Flow> &flow) {
            flows_.push_back(flow);
        }

        bool Protocol::GetParam(const string &key, string &v) {
            if (params_.find(key) != params_.end()) {
                v = params_[key];
                return true;
            }
            return false;
        }

        shared_ptr<Flow> Protocol::CreateFlow(const string &id) {
            for (auto &i:flows_) {
                if (i->getId() == id)
                    return shared_ptr<Flow>(i->Clone());
            }
            return nullptr;
        }

        const string &Protocol::getName() const {
            return name_;
        }

        bool CreateProtocol(const string &name, const unordered_map<string, string> &params,
                       const unordered_map<string, string> &templateParams, const IHandle &handle, Protocol &pro) {
            xbrother::protocol::Protocol protocol_info;
            if (!xbrother::protocol::protocol::unmarshal_protocol(name, protocol_info))
                return false;
            std::vector<string> kv;
            pro.setName(name);
            pro.setDesc(protocol_info.Description);
            pro.setPrivate(protocol_info.Private);
            //协议参数
            for (auto &i : protocol_info.Params) {
                kv.clear();
                xbrother::util::SplitString(i, '=', true, kv);
                if (kv.size() != 2)
                    continue;
                pro.AddParams(kv[0], kv[1]);
            }
            //构建Field
            std::vector<byte> buf;
            string str_tmp;
            for (auto &i : protocol_info.Fields_) {
                shared_ptr<Field> field = make_shared<Field>();
                field->setName(i.Name);
                field->setDesc(i.Desc);
                field->setLen(i.Length);
                field->setPadding(static_cast<FieldPadding>(i.Padding_mode), i.Padding_value);
                field->setParseFunc(i.Parse_function);
                field->setSource(static_cast<FieldSource>(i.Value_source));
                switch (field->GetFieldSource()) {
                    case FieldSource::protocolfile:
                        buf.clear();
                        if (field->Encode(i.Default, buf)) {
                            field->setDefault(buf);
                        } else {
                            Errorf("CreateProtocol field %s encode fail", i.Name.c_str());
                        }
                        break;
                    case FieldSource::templatefile:
                        if (pro.GetParam(i.Name, str_tmp)) {
                            buf.clear();
                            if ((templateParams.find(str_tmp) != templateParams.end())
                                  && field->Encode(templateParams.find(str_tmp)->second, buf)) {
                                field->setDefault(buf);
                            } else {
                                Errorf("CreateProtocol field %s(templateParams) cannot find %s", i.Name.c_str(), str_tmp.c_str());
                            }
                        } else {
                            Errorf("CreateProtocol field %s(templatefile) cannot get value", i.Name.c_str());
                        }
                        break;
                    case FieldSource::userinput:
                        if (pro.GetParam(i.Name, str_tmp)) {
                            buf.clear();
                            if ((params.find(str_tmp) != params.end()) && field->Encode(params.find(str_tmp)->second, buf)) {
                                field->setDefault(buf);
                            } else {
                                Errorf("CreateProtocol field %s(userinput) param %s cannot get value", i.Name.c_str(), str_tmp.c_str());
                            }
                        } else {
                            Errorf("CreateProtocol field %s(userinput) cannot get value", i.Name.c_str());
                        }
                        break;
                }
                pro.AddField(field);
            }
            //生成Packet
            for (auto &i : protocol_info.Packets_) {
                shared_ptr<Packet> packet = make_shared<Packet>(i.Id, i.Desc);
                for (auto &j : i.Fields) {
                    auto f = pro.GetField(j);
                    if (f == nullptr) {
                        Errorf("packet(id=%d) field(%s) not exits", i.Id, j.c_str());
                        return false;
                    }
                    packet->AddField(f);
                }
                for (auto &j : i.Actions_) {
                    if (j.Name.empty())
                        continue;
                    IPacketAction *action = CreatePacketAction(j.Name, j.Params);
                    if (action == nullptr) {
                        Errorf("packet(id=%d) action(%s) not exits", i.Id, j.Name.c_str());
                        return false;
                    }
                    packet->AddAction(shared_ptr<IPacketAction>(action));
                }
                pro.AddPacket(packet);
            }
            //生成Flow
            for (auto &i : protocol_info.Flows_) {
                shared_ptr<Flow> flow = make_shared<Flow>();
                flow->setId(i.Id);
                for (auto &j : i.Flow_control_) {
                    shared_ptr<Node> node = make_shared<Node>();
                    node->setId(j.Id);
                    node->setType(static_cast<NodeType>(j.Type));
                    if (pro.GetPacket(j.Packet_id) == nullptr) {
                        Errorf("flow(id=%s) node(id=%d) packet(%d) not exits", i.Id.c_str(), j.Id, j.Packet_id);
                        return false;
                    }
                    node->setPacket(pro.GetPacket(j.Packet_id));
                    unordered_map<string, string> pv;
                    xbrother::util::SplitStringToMap(j.Params, ';', '=', pv);
                    node->setParams(pv);
                    for (auto &k : j.Actions_) {
                        if (k.Name.empty())
                            continue;
                        INodeAction *action = CreateNodeAction(k.Name, k.Params, handle);
                        if (action == nullptr) {
                            Errorf("flow(id=%s) node(id=%d) action(%s) not exits", i.Id.c_str(), j.Id, k.Name.c_str());
                            return false;
                        }
                        node->AddAction(shared_ptr<INodeAction>(action));
                    }
                    flow->AddNode(node);
                }
                pro.AddFlow(flow);
            }
            return true;
        }
    } // namespace binary_driver
} // namespace xbrother