#include "encode_board_info.h"
#include <Poco/JSON/Parser.h>
#include "Poco/Dynamic/Var.h"
#include <exception>
#include "common/log.h"
#include <sstream>

#ifdef SHM
#include "proto/bizmod.v1/value.pb.h"
#endif
using namespace xbrother::pub;
using namespace std;
using namespace Poco::JSON;
using namespace Poco::Dynamic;
using namespace Poco;
using namespace xbrother;

namespace xbrother {
    namespace pub {
        string encodeBoradInfo::encodeJson(const boradInfo &info, const spotInfo &spots) {
            try {
                Object borad;
                borad.set("resource_id", info->GetResource());
                borad.set("timestamp", std::to_string(info->GetTimestamp()));
                borad.set("status", info->GetStatus());
                borad.set("value", std::to_string(info->GetStatus()));
                Object labels;
                labels.set("quality", std::to_string(info->GetStatus()));
                borad.set("labels", labels);
                Var json(borad);
                stringstream body;
                body << json.toString() << "\r\n";
                for (const auto &s :spots) {
                    Object spot;
                    spot.set("resource_id", s->GetResource());
                    spot.set("timestamp", std::to_string(s->GetTimestamp()));
                    spot.set("status", s->GetStatus());
                    spot.set("value", s->GetValue());
                    Object labels;
                    labels.set("quality", std::to_string(s->GetQuality()));
                    borad.set("labels", labels);
                    Var json(spot);
                    body << json.toString() << "\r\n";
                }
                return body.str();
            } catch (exception &e) {
                Errorf("encode boradinfo fail message:%s", e.what());
                return "";
            }
        }

        bool encodeBoradInfo::encodeAMQP(const xbrother::pub::boradInfo &info, const xbrother::pub::spotInfo &spots, bool v3, string &outData) {
            try {
                Object board;
                board.set("resource_id", info->GetResource());
                board.set("timestamp", info->GetTimestamp());
                board.set("status", info->GetStatus());
                board.set("real_value", std::to_string(info->GetStatus()));
                std::vector<Poco::JSON::Object> json_spots;
                for (const auto &s :spots) {
                    Object spot;
                    if (v3) {
                        spot.set("resource_id", info->GetResource() + "_" + std::to_string(s->GetID()));
                    } else {
                        spot.set("resource_id", s->GetResource());
                    }
                    spot.set("timestamp", s->GetTimestamp());
                    spot.set("status", s->GetStatus());
                    spot.set("real_value", s->GetValue());
                    json_spots.push_back(spot);
                }
                board.set("spots", json_spots);
                std::stringstream ss;
                board.stringify(ss, 2);
                outData = ss.str();
                return true;
            } catch (exception &e) {
                Errorf("encode boradinfo fail message:%s", e.what());
                return false;
            }
        }

#ifdef SHM
        bool encodeBoradInfo::encodeMsg2ProtoBuf(const shared_ptr<pub::boardMsg> &bMsg, string &outData){
            bizmod::ValpkgBundle valBudle;
            bizmod::Valpkg *newValpkg = valBudle.add_spots();
            newValpkg->set_resource_id(bMsg->resource_id);
            newValpkg->set_value(std::to_string(bMsg->status));
            newValpkg->set_status(bMsg->status);
            newValpkg->set_timestamp(bMsg->timestamp);

            for (const auto &s :bMsg->spot_msg) {
                if(s){
                    newValpkg = valBudle.add_spots();
                    newValpkg->set_resource_id(s->resource_id);
                    newValpkg->set_value(s->value);
                    newValpkg->set_status(s->status);
                    newValpkg->set_timestamp(s->timestamp);
                }
            }

            valBudle.SerializeToString(&outData);
            return true;
        }

        bool encodeBoradInfo::encodeProtoBuf(const xbrother::pub::boradInfo &info, const xbrother::pub::spotInfo &spots, string &outData){
            bizmod::ValpkgBundle valBudle;
            bizmod::Valpkg *newValpkg = valBudle.add_spots();
            newValpkg->set_resource_id(info->GetResource());
            newValpkg->set_value(std::to_string(info->GetStatus()));
            newValpkg->set_status(info->GetStatus());
            newValpkg->set_timestamp(info->GetTimestamp());

            for (const auto &s :spots) {
                newValpkg = valBudle.add_spots();
                newValpkg->set_resource_id(s->GetResource());
                newValpkg->set_value(s->GetValue());
                newValpkg->set_status(s->GetStatus());
                newValpkg->set_timestamp(s->GetTimestamp());
            }

            valBudle.SerializeToString(&outData);
            return true;
        }
#endif
    }
}