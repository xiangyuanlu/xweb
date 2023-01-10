#ifndef XBOARD_CM_HTTP_H
#define XBOARD_CM_HTTP_H
#include <memory>
#include <vector>
#include "lib/http_client/http_client.h"
#include "cmjson.h"

using namespace std;
namespace xbrother {
    namespace resource {
        class CMHttp : public IResource {
        public:
            CMHttp();

            ~CMHttp() override;

            shared_ptr<IBoardItem> QueryBoardByResourceID(const string &resourceID) override;

            bool GetAllBoards(BoardItems &items) override;

            void AddBoard(const unordered_map<string, string> &info) override;

            void DelBoard(const string &resource_id) override;

            bool Init(unordered_map<string, string> &params);

        private:
            int port_;
            int timeout_;
            int retry_times_;
            string addr_;
            string list_uri_;
            string info_uri_;
            std::vector<shared_ptr<IBoardItem>> list_;

            void getInfo(const string &resourceID, string &info);
        };
    } // namespace resource
} // namespace xbrother

#endif //XBOARD_CM_HTTP_H
