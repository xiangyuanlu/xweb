#ifndef XBROTHER_COLLECT_MANAGER_H
#define XBROTHER_COLLECT_MANAGER_H

#include <map>
#include <string>
#include <memory>
#include <mutex>

#include "resource/resource.h"
#include "board_info.h"
#include "collect_handle.h"

using namespace std;
using namespace xbrother::resource;

namespace xbrother {
    namespace equipment {
        class CollectManagerBase : public IHandle {
        public:
            CollectManagerBase();

            ~CollectManagerBase() override;

            const shared_ptr<xbrother::transfer::ITransfer> &GetTransferHandle() const override;

            bool Update(const string &resource_id);

            bool Delete(const string &resource_id);

            void GetCollectBoards(list<shared_ptr<Board>> &boards);

            shared_ptr<Board> GetBoard(const string &resource_id);

        protected:
            shared_ptr<IResource> resource_;
            mutex transfer_lock_;

            bool doUpdate(const string &resource_id);

            bool createTransfer(const string &params);

            void addBoard(const string &resource_id, const shared_ptr<Board> &board);

            void deleteBoard(const string &resource_id);

            void checkUpdate(const string &resource_id);

        private:
            mutex lock_;
            map<string, shared_ptr<Board>> boards_;
            shared_ptr<xbrother::transfer::ITransfer> transfer_;
            string transfer_params_;
        };
    } //namespace equipment
} // namespace xbrother

#endif //XBROTHER_COLLECT_MANAGER_H
