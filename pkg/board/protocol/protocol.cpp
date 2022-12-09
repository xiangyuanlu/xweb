#include <vector>
#include "Poco/JSON/Parser.h"
#include "Poco/Dynamic/Var.h"
#include "handy/file.h"
#include "protocol.h"

using namespace std;
using namespace Poco::JSON;
using namespace Poco::Dynamic;
using namespace Poco;
using namespace handy;

namespace xbrother {
    namespace protocol {
        string protocol::dirPath_ = "";

        //解析协议内容
        bool protocol::unmarshal(const string &data, Protocol &pro) noexcept {
            if (data.empty()) {
                Errorf("param is nil");
                return false;
            }
            try {
                Parser parser;
                Var result;
                result = parser.parse(data);
                Object::Ptr obj = result.extract<Object::Ptr>();
                if (obj->size() == 0) {
                    Errorf("protocol unmarsha fail, obj size == 0");
                    return false;
                }
                DynamicStruct ds = *obj;
                pro.Protocol = ds["protocol"].convert<string>();
                pro.Description = ds["description"].convert<string>();
                for (const auto &d : ds["transfer"]) {
                    pro.Transfer.push_back(d.convert<string>());
                }
                for (const auto &d : ds["params"]) {
                    pro.Params.push_back(d.convert<string>());
                }
                pro.Private = ds["private"].convert<string>();
                for (const auto &d : ds["fields"]) {
                    Fields fs = {
                        .Value_source = d["value_source"].convert<int>(),
                        .Padding_value = d["padding_value"].convert<string>(),
                        .Convert_function = d["convert_function"].convert<string>(),
                        .Name = d["name"].convert<string>(),
                        .Desc = d["desc"].convert<string>(),
                        .Parse_function = d["parse_function"].convert<string>(),
                        .Padding_mode = d["padding_mode"].convert<int>(),
                        .Length = d["length"].convert<int>(),
                        .Default = d["default"].convert<string>(),
                    };
                    pro.Fields_.push_back(fs);
                }
                for (const auto &b : ds["packets"]) {
                    Packets p = {
                        .Id = b["id"].convert<int>(),
                        .Desc = b["desc"].convert<string>(),
                    };
                    for (const auto &f : b["fields"]) {
                        p.Fields.push_back(f.convert<string>());
                    }
                    for (const auto &a : b["actions"]) {
                        Actions action;
                        action.Name = a["name"].convert<string>();
                        for (const auto &param : a["params"]) {
                            action.Params.push_back(param.convert<string>());
                        }
                        p.Actions_.push_back(action);
                    }
                    pro.Packets_.push_back(p);
                }
                for (const auto &f : ds["flows"]) {
                    Flows flow = {
                        .Id = f["id"].convert<string>(),
                    };
                    for (const auto &tr : f["flow_control"]) {
                        Flow_control con = {
                            .Id = tr["id"].convert<int>(),
                            .Type = tr["type"].convert<int>(),
                        };
                        con.Packet_id = tr["packet_id"].convert<int>();
                        con.Params = tr["params"].convert<string>();
                        for (const auto &a : tr["actions"]) {
                            Actions action;
                            action.Name = a["name"].convert<string>();
                            for (const auto &param : a["params"]) {
                                action.Params.push_back(param.convert<string>());
                            }
                            con.Actions_.push_back(action);
                        }
                        flow.Flow_control_.push_back(con);
                    }
                    pro.Flows_.push_back(flow);
                }
            } catch (...) {
                Errorf("unkonw error json data:%s", data.c_str());
                return false;
            }
            return true;
        }

        bool protocol::unmarshal_protocol(const string &file, Protocol &pro) noexcept {
            string path = dirPath_ + "/" + file + ".json";
            if (!file::fileExists(path)) {
                Errorf("unmarshal fail json path:%s is not exist", path.c_str());
                return false;
            }
            string context;
            auto status = file::getContent(path, context);
            if (!status.ok()) {
                Errorf("get file:%s content fail message:%s", path.c_str(), status.msg());
                return false;
            }
            if (!unmarshal(context, pro)) {
                Errorf("unmarshal_protocol fail");
                return false;
            }
            return true;
        }

        bool protocol::marshal_protocol(const Protocol &pro, string &data) noexcept {
            try {
                Object protoObj;
                protoObj.set("protocol", pro.Protocol);
                protoObj.set("description", pro.Description);
                protoObj.set("transfer", pro.Transfer);
                protoObj.set("params", pro.Params);
                protoObj.set("private", pro.Private);

                vector<Object> fields;
                for (const auto &f : pro.Fields_) {
                    Object field;
                    field.set("name", f.Name);
                    field.set("desc", f.Desc);
                    field.set("length", f.Length);
                    field.set("value_source", f.Value_source);
                    field.set("default", f.Default);
                    field.set("parse_function", f.Parse_function);
                    field.set("padding_mode", f.Padding_mode);
                    field.set("padding_value", f.Padding_value);
                    field.set("convert_function", f.Convert_function);
                    fields.push_back(field);
                }
                protoObj.set("fields", Var(fields));
                vector<Object> packets;
                for (const auto &p : pro.Packets_) {
                    Object packet;
                    packet.set("id", p.Id);
                    packet.set("desc", p.Desc);
                    vector<Object> actions;
                    for (const auto &a : p.Actions_) {
                        Object action;
                        action.set("name", a.Name);
                        action.set("params", a.Params);
                        actions.push_back(action);
                    }
                    packet.set("actions", actions);
                    packet.set("fields", p.Fields);
                    packets.push_back(packet);
                }
                protoObj.set("packets", packets);
                vector<Object> flows;
                for (const auto &f : pro.Flows_) {
                    Object flow;
                    flow.set("id", f.Id);
                    vector<Object> flows_controls;
                    for (const auto &l : f.Flow_control_) {
                        Object flows_control;
                        flows_control.set("id", l.Id);
                        flows_control.set("type", l.Type);
                        vector<Object> actions;
                        for (const auto &a : l.Actions_) {
                            Object action;
                            action.set("name", a.Name);
                            action.set("params", a.Params);
                            actions.push_back(action);
                        }
                        flows_control.set("actions", actions);
                        flows_control.set("packet_id", l.Packet_id);
                        flows_control.set("params", l.Params);
                        flows_controls.push_back(flows_control);
                    }
                    flow.set("flow_control", flows_controls);
                    flows.push_back(flow);
                }
                protoObj.set("flows", flows);
                Var json(protoObj);
                data = json.toString();
            } catch (...) {
                Errorf("marsh protocol exception");
                return false;
            }
            return true;
        }
    } // namespace protocol
} // namespace xbrother