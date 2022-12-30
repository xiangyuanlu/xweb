#pragma once
#include <string>
#include <unordered_map>
#include "resource.h"

using namespace std;
namespace xbrother {
    namespace resource {
        class BoardItemJson : public IBoardItem {
        public:
            BoardItemJson();

            ~BoardItemJson();

            string ResourceID();

            string Transfer();

            void SetValue(const string &key, const string &value);

            bool IsCollect();

            bool IsDeleted();

            string Protocol();

            string GetInfoByKey(const string key);

            void updateCollect();

        private:
            bool collect_;
            unordered_map<string, string> values_;
        };

        class Cmjson : public IResource {
        public:
            Cmjson(const string &filepath);

            ~Cmjson();

            bool Init();

            shared_ptr<IBoardItem> QueryBoardByResourceID(const string &resourceID) override;

            bool GetAllBoards(BoardItems &items) override;

            void AddBoard(const unordered_map<string, string> &info) override;

            void DelBoard(const string &resource_id) override;

        private:
            string path_;
        };

    } // namespace resource
} // namespace xbrothe 
