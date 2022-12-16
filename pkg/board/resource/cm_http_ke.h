#ifndef XBOARD_CM_HTTP_KE_H
#define XBOARD_CM_HTTP_KE_H
#include <memory>
#include <vector>
#include <mutex>
#include "Poco/JSON/Parser.h"
#include "lib/http_client/http_client.h"
#include "lib/http_client/http_poco_client.h"
#include "cmjson.h"

using namespace std;
namespace xbrother {
    namespace resource {
        class CMHttpKE : public IResource {
        public:
            CMHttpKE();

            ~CMHttpKE() override;

            shared_ptr<IBoardItem> QueryBoardByResourceID(const string &resourceID) override;

            bool GetAllBoards(BoardItems &items) override;

            void AddBoard(const unordered_map<string, string> &info) override;

            void DelBoard(const string &resource_id) override;

            bool Init(unordered_map<string, string> &params);

        private:
            int port_;
            int timeout_;
            int retry_times_;
            int per_count_;
            mutex lock_;
            string addr_;
            string list_uri_;
            string count_uri_;
            string info_uri_;
            std::vector<shared_ptr<IBoardItem>> list_;

            void getInfo(const string &resourceID, string &info);

            void getInfoPoco(const string &resourceID, string &info);

            shared_ptr<BoardItemJson> parseBoard(Poco::JSON::Object::Ptr data);

            int getBoardCount();

            bool getList(int num, int size, string &info);

            bool getListPoco(int num, int size, string &info);
        };
    } // namespace resource
} // namespace xbrother

#endif //XBOARD_CM_HTTP_KE_H
