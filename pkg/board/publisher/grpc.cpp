#ifdef GRPC
#include "grpc.h"
#include <mutex>
#include "common/log.h"
#include <Poco/NumericString.h>

using namespace std;
using namespace grpc;
using namespace valuePublisher;
using namespace handy;
using namespace xbrother;


namespace xbrother {
    namespace pub {
        bool grpcPush::push(const boradInfo &info, const spotInfo &spots) {
            auto cli = getClient();
            if (cli) {
                Debugf("grpc push data add task backgroud");
                DeviceData req;
                req.set_resourceid(info->GetResource());
                req.set_timestamp(info->GetTimestamp());
                req.set_status(info->GetStatus());
                req.set_realvalue(std::to_string(info->GetStatus()));
                for (auto &s :spots) {
                    auto sp = req.add_spots();
                    sp->set_resourceid(s->GetResource());
                    sp->set_timestamp(s->GetTimestamp());
                    sp->set_status(s->GetStatus());
                    sp->set_realvalue(s->GetValue());
                    sp->set_quality(s->GetQuality());
                }
                pool_->addTask([cli, req] {
                    if (cli) {
                        Debugf("grpc push data start");
                        cli->push(req);
                    }
                });
            }
        }

        void grpcPush::init(const baseOption *option) {
            option_ = *option;
            pool_ = new ThreadPool(option_.thread_num);
            Debugf("grpc push init thrad pool size:%d", option_.thread_num);
            for (int i = 0; i < option_.conn_num; i++) {
                clients_.push_back(shared_ptr<client>(new client(grpc::CreateChannel( option_.url, grpc::InsecureChannelCredentials()))));
                Debugf("grpc crate client url:%s", option_.url.c_str());
            }
        }

        shared_ptr<grpcPush::client> grpcPush::getClient() {
            static mutex lock;
            static int index = 0;
            lock_guard <mutex> m(lock);
            Debugf("grpc get client index:%d clients size:%d", index, clients_.size());
            if (index >= clients_.size()) {
                index = 0;
                return clients_[index++];
            }
            return clients_[index++];
        }

        void grpcPush::client::push(const DeviceData &request) {
            PushRes res;
            ClientContext context;
            Debugf("grpc pushlist data  resourceid:%s timestamp:%lld,status:%d realvalue:%s",
                   request.resourceid().c_str(), request.timestamp(), request.status(), request.realvalue().c_str());
            Status status = stub_->PushData(&context, request, &res);
            if (status.ok()) {
                Debugf("grpc pushlist data is sucess resourceid:%s timestamp:%lld,status:%d realvalue:%s",
                       request.resourceid().c_str(), request.timestamp(), request.status(), request.realvalue().c_str());
            } else {
                Errorf("grpc pushlist data fail error_code:%d message:%s errorcode:%d", status.error_code(), status.error_message().c_str(), res.errcode());
            }
        }
    }
}
#endif
