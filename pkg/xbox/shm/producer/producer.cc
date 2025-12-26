#if 1
#include "xshm.h"
#include <unistd.h>
using namespace std;


int main(int argc, char** argv) {
    string shm_name = "xnorth";
    IShm *pShm = GetShm(shm_name);
    pShm->SetOption("/dev/shm/", 1, SHM_BUF_DEFAULT_SIZE);
    if (pShm->Open() < 0) {
        cout<<"open fail"<<endl;
        return -1;
    }
    pShm->AddRemotePort(101);
    pShm->Clear();
    pShm->SetThreshold(100, 5 * 1000);
    sleep(3);
    for (int i = 0; i < 10; i++) {
        string content = "abcdefgh_" + to_string(i) + ",";
        cout<<shm_name<<" write size:"<<content.size()<<endl;
        pShm->Push(content.c_str(), content.size());
        sleep(1);
    }

    //pShmMgr->Close(shm_name);

    return 0;
}

#endif