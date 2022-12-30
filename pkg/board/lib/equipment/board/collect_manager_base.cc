#include <unordered_map>
#include <time.h>
#include <sys/time.h>
#include <chrono>
#include <thread>

#include "resource/resource_helper.h"
#include "collect_manager_base.h"

namespace xbrother {
    namespace equipment {
        CollectManagerBase::CollectManagerBase() : resource_(xbrother::resource::ResourceHelper::getHelper().getResource()), transfer_(nullptr) {
        }

        CollectManagerBase::~CollectManagerBase() {
        }

        bool CollectManagerBase::Update(const string &resource_id) {
            return doUpdate(resource_id);
        }

        bool CollectManagerBase::Delete(const string &resource_id) {
            lock_guard<mutex> lock(lock_);
            auto r = boards_.find(resource_id);
            if (r != boards_.end()) {
                boards_.erase(r);
                if (transfer_ != nullptr) {
                    Errorf("CollectManagerBase %s close transfer", resource_id.c_str());
                    transfer_->Close();
                    std::this_thread::sleep_for(std::chrono::milliseconds(2000));
                    Errorf("CollectManagerBase %s close transfer again", resource_id.c_str());
                    transfer_->Close();
                }
            }
            return true;
        }

        void CollectManagerBase::GetCollectBoards(list<shared_ptr<Board>> &boards) {
            lock_guard<mutex> lock(lock_);
            for (auto &item : boards_) {
                boards.push_back(item.second);
            }
        }

        shared_ptr<Board> CollectManagerBase::GetBoard(const string &resource_id) {
            lock_guard<mutex> lock(lock_);
            auto r = boards_.find(resource_id);
            if (r != boards_.end())
                return r->second;
            return nullptr;
        }

        bool CollectManagerBase::doUpdate(const string &resource_id) {
            return false;
        }

        const shared_ptr<xbrother::transfer::ITransfer> &CollectManagerBase::GetTransferHandle() const {
            return transfer_;
        }

        bool CollectManagerBase::createTransfer(const string &params) {
            lock_guard<mutex> lock(lock_);
            if (transfer_ != nullptr) {
                if (params == transfer_params_) {
                    return true;
                }
                for (auto &item : boards_) {
                    if (item.second == nullptr || item.second->getInfo() == nullptr) {
                        continue;
                    }
                    //40486: 同一个组下，规格要求实现可以实时修改通信参数，而无需关注同组下是否正在采集
#if 0
                    //agent底下只要有一个设备正在采集就不能修改transfer参数
                    if (item.second->getInfo()->is_collect) {
                        return true;
                    }
#endif
                }
                transfer_->Reset(params);
                transfer_params_ = params;
                return true;
            }
            auto t = xbrother::transfer::CreateTransfer(params.c_str());
            if (t == nullptr) {
                return false;
            }
            transfer_.reset(t);
            //transfer_->Connect();默认不打开设备
            transfer_params_ = params;
            return true;
        }

        void CollectManagerBase::addBoard(const string &resource_id, const shared_ptr<Board> &board) {
            lock_guard<mutex> lock(lock_);
            boards_[resource_id] = board;
        }

        void CollectManagerBase::deleteBoard(const string &resource_id) {
            lock_guard<mutex> lock(lock_);
            if (boards_.find(resource_id) != boards_.end()) {
                if (boards_[resource_id] != nullptr) {
                    boards_[resource_id]->getInfo()->is_collect = false;
                }
                boards_.erase(resource_id);
                if (transfer_ != nullptr) {
                    transfer_->Close();
                }
                Errorf("deleteBoard %s", resource_id.c_str());
            }
        }

        void CollectManagerBase::checkUpdate(const string &resource_id) {
            lock_guard<mutex> lock(lock_);
            //更新设备，先移除
            if (boards_.find(resource_id) != boards_.end()) {
                if (boards_[resource_id] != nullptr) {
                    boards_[resource_id]->getInfo()->is_collect = false;
                }
                boards_.erase(resource_id);
                Errorf("checkUpdate erase %s", resource_id.c_str());
            }
            if (boards_.empty()) {
                Infof("%s boards empty", __FUNCTION__);
                if (transfer_ != nullptr) {
                    transfer_->Close();
                    Infof("%s boards empty transfer close", __FUNCTION__);
                    transfer_ = nullptr;
                }
            }
        }
    } //namespace equipment
} // namespace xbrother