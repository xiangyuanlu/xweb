#ifdef HTTP
#include "http.h"
#include "common/log.h"
#include <sstream>
#include "lib/util/strings.h"
#include "encode_board_info.h"

using namespace std;
using namespace xbrother;
namespace xbrother {
    namespace pub {
        bool httpPush::push(const boradInfo &info, const spotInfo &spots) {
            auto cli = getClient();
            if (cli) {
                Debugf("http push data add task backgroud");
                auto data = encodeBoradInfo::encodeJson(info, spots);
                if (data == "") {
                    Errorf("encode borad info json is null");
                    return false;
                }
                pool_->addTask([cli, data] {
                    if (cli) {
                        Debugf("####http push data start");
                        cli->push(data);
                    }
                });
            }
        }

        void httpPush::init(const baseOption *option) {
            option_ = *option;
            pool_ = new handy::ThreadPool(option_.thread_num, option_.task_mum);
            auto value = option_.url.substr(option_.url.find("//") + 2);
            auto info = value.substr(0, value.find("/"));
            auto route = value.substr(value.find("/"));
            auto datas = util::Split(":", info);
            auto host = datas[0];
            auto port = stoi(datas[1]);
            Debugf("http push init thrad pool size:%d url:%s port:%d host:%s", option_.thread_num, info.c_str(), port, host.c_str());
            for (int i = 0; i < option_.conn_num; i++) {
                clients_.push_back(shared_ptr<client>(new client(host, port, route)));
                Debugf("http crate client url:%s host:%s port:%d route:%s", option_.url.c_str(), host.c_str(), port, route.c_str());
            }
        }

        shared_ptr<httpPush::client> httpPush::getClient() {
            static mutex lock;
            static int index = 0;
            lock_guard <mutex> m(lock);
            Debugf("http get client index:%d clients size:%d", index, clients_.size());
            if (index >= clients_.size()) {
                index = 0;
                return clients_[index++];
            }
            return clients_[index++];
        }

        void httpPush::client::push(const string &data) {
            //TODO最后确认一下返回值post成功或失败
            string res;
            if (!httpClient_->POST(route_, data, res)) {
                Errorf("http push fail");
                return;
            }
            Debugf("http push OK data:%s", res.c_str());
        }
    }
}
#endif
