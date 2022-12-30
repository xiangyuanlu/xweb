#if 1
#include "xshm.h"
using namespace std;

int main(int argc, char** argv) {
    string shm_name = "xweb-xnorth";
    IShm *pShm = GetShm(shm_name);
    pShm->SetOption("/dev/shm/", 1, SHM_BUF_DEFAULT_SIZE);
    if (pShm->Open(true) < 0) {
        cout<<"open fail"<<endl;
        return -1;
    }
    pShm->SetListenPort(101);
    char *buf = nullptr;
    int size = 0;
    int i = 0;
    while (i < 10) {
        cout<<shm_name<<" start pop "<<i++<<endl;
        if (pShm->Pop(&buf, size) < 0) {
            cout<<"pop fail"<<endl;
            break;
        }
        if (size == 0) {
            cout<<"pop size == 0, continue"<<endl;
            continue;
        }
        cout<<"size:"<<size<<endl;
        char buf2[100] = {0};
        if (buf == nullptr) {
            cout<<"buf is nullptr"<<endl;
            continue;
        }
        memcpy(buf2, buf, size);
        //string s_content(buf2);
        cout<<shm_name<<" pop size:"<<size<<", content:"<<buf2<<endl;
        if (buf[1] == 'q') {
            break;
        }
    }
    //pShmMgr->Close(shm_name);

    return 0;
}

#endif