#include "cmjson.h"
#include <Poco/JSON/Parser.h>
#include <Poco/Dynamic/Struct.h>
#include <Poco/FileStream.h>
#include <Poco/File.h>

namespace xbrother {
    namespace resource {
        BoardItemJson::BoardItemJson() : collect_(true) {
        }

        BoardItemJson::~BoardItemJson() {
        }

        string BoardItemJson::ResourceID() {
            return GetInfoByKey("resource_id");
        }

        string BoardItemJson::Transfer() {
            return GetInfoByKey("transfer");
        }

        void BoardItemJson::SetValue(const string &key, const string &value) {
            values_[key] = value;
        }

        bool BoardItemJson::IsCollect() {
            return collect_;
        }

        bool BoardItemJson::IsDeleted() {
            return false;
        }

        string BoardItemJson::Protocol() {
            return GetInfoByKey("protocol");
        }

        string BoardItemJson::GetInfoByKey(const string key) {
            if (values_.find(key) == values_.end()) {
                return "";
            }
            return values_[key];
        }

        void BoardItemJson::updateCollect() {
            if (values_.find("is_collect") == values_.end()) {
                collect_ = false;
                return;
            }
            collect_ = values_["is_collect"] != "0";
        }

        Cmjson::Cmjson(const string &filepath) : path_(filepath) {
        }

        Cmjson::~Cmjson() {

        }

        bool Cmjson::Init() {
            Poco::File inputFile(path_);
            return inputFile.exists();
        }

        shared_ptr<IBoardItem> Cmjson::QueryBoardByResourceID(const string &resourceID) {
            Poco::JSON::Parser parser;
            try {
                Poco::FileInputStream f(path_);
                parser.parse(f);
                if (parser.result().type() != typeid(Poco::JSON::Object::Ptr))
                    return nullptr;
                Poco::JSON::Object::Ptr obj = parser.result().extract<Poco::JSON::Object::Ptr>();
                if (obj->size() == 0) {
                    return nullptr;
                }
                Poco::JSON::Array::Ptr boards = obj->getArray("boards");
                for (auto i = boards->begin(); i != boards->end(); i++) {
                    Poco::JSON::Object::Ptr item = i->extract<Poco::JSON::Object::Ptr>();
                    if (item->get("resource_id").isEmpty() ||
                        resourceID.compare(item->get("resource_id").convert<string>()) != 0) {
                        continue;
                    }
                    shared_ptr<BoardItemJson> board = make_shared<BoardItemJson>();
                    for (auto j = item->begin(); j != item->end(); j++) {
                        board->SetValue(j->first, j->second.convert<string>());
                    }
                    board->updateCollect();
                    return board;
                }
            } catch (...) {
                return nullptr;
            }
            return nullptr;
        }

        bool Cmjson::GetAllBoards(BoardItems &items) {
            Poco::JSON::Parser parser;
            try {
                Poco::FileInputStream f(path_);
                parser.parse(f);
                if (parser.result().type() != typeid(Poco::JSON::Object::Ptr))
                    return false;
                Poco::JSON::Object::Ptr obj = parser.result().extract<Poco::JSON::Object::Ptr>();
                if (obj->size() == 0) {
                    return false;
                }
                Poco::JSON::Array::Ptr boards = obj->getArray("boards");
                for (auto i = boards->begin(); i != boards->end(); i++) {
                    Poco::JSON::Object::Ptr item = i->extract<Poco::JSON::Object::Ptr>();
                    Poco::DynamicStruct ds = *item;
                    if (ds["resource_id"].isEmpty() || ds["protocol"].isEmpty() || ds["transfer"].isEmpty()) {
                        //
                        continue;
                    }
                    shared_ptr<BoardItemJson> board = make_shared<BoardItemJson>();
                    for (auto j = item->begin(); j != item->end(); j++) {
                        board->SetValue(j->first, j->second.convert<string>());
                    }
                    board->updateCollect();
                    items.push_back(board);
                }
            } catch (...) {

            }
            return true;
        }

        void Cmjson::AddBoard(const unordered_map<string, string> &info) {

        }

        void Cmjson::DelBoard(const string &resource_id) {

        }

    } // namespace resource
} // namespace xbrothe 
