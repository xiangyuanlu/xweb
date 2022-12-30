#ifdef SHM
#include "shm.h"
#include <algorithm>
#include <cstdio>
#include "common/log.h"
#include "encode_board_info.h"
using namespace std;

namespace xbrother {
    namespace pub {
        bool shm::pushMsg(const shared_ptr<pub::boardMsg> &bMsg) {
            string data;
            encodeBoradInfo::encodeMsg2ProtoBuf(bMsg, data);
            if (m_pShm != nullptr) {
                m_pShm->Push(data.c_str(), data.size());
            }
            return true;
        }

        bool shm::push(const boradInfo &info,const spotInfo &sport) {
            string data;
            encodeBoradInfo::encodeProtoBuf(info, sport, data);
            if (m_pShm != nullptr) {
                m_pShm->Push(data.c_str(), data.size());
            }
            return true;
        }

        void shm::init(const baseOption *option) {
            printf("shm::init\n");
            cout << "init shm" << endl;
            m_sShmName = "xboard";
            m_pShm = GetShm(m_sShmName);
            if (m_pShm == nullptr) {
                cout<<"GetShm fail"<<endl;
                return;
            }

            m_pShm->SetOption("/dev/shm/", 2, SHM_BUF_DEFAULT_SIZE);
            if (m_pShm->Open() < 0) {
                cout<<"open fail"<<endl;
                return;
            }
            m_pShm->AddRemotePort(102);
            m_pShm->Clear();
            m_pShm->SetThreshold(100, 5 * 1000);
        }

        shm::~shm(){
        }
    } // namespace pub
} // namespace xboard
#endif
