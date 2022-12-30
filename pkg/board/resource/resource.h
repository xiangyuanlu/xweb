#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <string>

using namespace std;
namespace xbrother {
    namespace resource {
        class IBoardItem {
        public:
            IBoardItem() {};

            virtual ~IBoardItem() {};

            virtual string ResourceID() = 0;

            virtual string Transfer() = 0;

            virtual bool IsCollect() = 0;

            virtual bool IsDeleted() = 0;

            virtual string Protocol() = 0;

            virtual string GetInfoByKey(const string key) = 0;
        };

        typedef std::vector<shared_ptr<IBoardItem>> BoardItems;

        class IResource {
        private:
            /* data */
        public:
            IResource() {};

            virtual ~IResource() {};

            virtual shared_ptr<IBoardItem> QueryBoardByResourceID(const string &resourceID) = 0;

            virtual bool GetAllBoards(BoardItems &items) = 0;

            virtual void AddBoard(const unordered_map<string, string> &info) = 0;

            virtual void DelBoard(const string &resource_id) = 0;
        };

        IResource *CreateResource(unordered_map<string, string> &params);
    } // namespace resource
} // namespace xbrother