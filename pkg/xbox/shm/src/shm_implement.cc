#include "shm_implement.h"

#include <chrono>
#include <unistd.h>
#include <stdlib.h>
#include <thread>
#include "common/log.h"

ShareMemory::ShareMemory(const string &operator_name) {
    m_pShmAddr = nullptr;
    m_sOperatorName = operator_name;
    m_semr = nullptr;
    m_semw = nullptr;
    m_msg_num = 0;
}

ShareMemory::~ShareMemory() {
    if (m_iShmId >= 0) {
        Close();
    }
    if (m_semr) {
        sem_close(m_semr);
    }
    if (m_semw) {
        sem_close(m_semw);
    }

    for (auto &iter : m_vctRemoteRSem) {
        if (iter.second != nullptr) {
            sem_close(iter.second);
        }
    }
}

int ShareMemory::SetOption(const string &shm_dir, int shm_file_id, int size) {
    m_sShmDir = shm_dir;
    m_iShmFileId = shm_file_id;
    m_iShmSize = size;
    return 0;
}

int ShareMemory::Open() {
    //获取共享内存的key
    m_key = ftok(m_sShmDir.c_str(), m_iShmFileId);
    if (m_key < 0) {
        Errorf("%s fail: ftok fail", __FUNCTION__);
        return -1;
    }

    //创建或获取共享内存
    m_iShmId = shmget(m_key, m_iShmSize, IPC_CREAT | IPC_EXCL | 0666);//内存创建者拥有读写权限，其余用户创建的进程只能读取
    if (m_iShmId < 0) {
        Errorf("%s fail: shmget fail", __FUNCTION__);
        m_iShmId = shmget(m_key, m_iShmSize, IPC_CREAT);
    }

    if (m_iShmId < 0) {
        Errorf("%s fail: m_iShmId < 0", __FUNCTION__);
        return -1;
    }

    //映射共享内存 到 进程内存
    m_pShmAddr = (char *) shmat(m_iShmId, nullptr, 0);
    if (m_pShmAddr == nullptr) {
        Errorf("%s fail: shmat fail", __FUNCTION__);
        return -1;
    }

    string temp = "shm_" + to_string(m_iShmFileId) + "_w";
    m_semw = sem_open(temp.c_str(),  O_CREAT | O_RDWR, 0666, 1);
    if (m_semw == SEM_FAILED) {
        Errorf("%s fail: sem_open fail", __FUNCTION__);
        return -1;
    }
    return 0;
}

int ShareMemory::Push(const char *data, int size) {
    std::lock_guard <std::mutex> guard(m_mutex);
    int send_len = 0;
    if (m_msg_num > 255) {
        m_msg_num = 0;
    } else {
        m_msg_num++;
    }
    int hend_len = sizeof(int) * 2;//共享内存第一个字节存消息序号，第二个字节存消息长度
    while (size > send_len) {
        bool bSleep = false;
        for (auto &iter : m_vctRemoteRSem) {
            if (sem_trywait(m_semw) != 0) {
                bSleep = true;
            }
        }
        if (bSleep) {
            usleep(1000000);//sleep 1s
        }
        memset(m_pShmAddr, 0, m_iShmSize);
        memcpy(m_pShmAddr, &m_msg_num, sizeof(int));
        memcpy(m_pShmAddr + sizeof(int), &size, sizeof(int));
        if (size - send_len - hend_len >= m_iShmSize) {
            int len = m_iShmSize - hend_len -1;
            memcpy(m_pShmAddr + hend_len, data + send_len, len);
            send_len += m_iShmSize - hend_len -1;
        } else {
            memcpy(m_pShmAddr + hend_len, data + send_len, size - send_len);
            send_len = size;
        }

        for (auto &iter : m_vctRemoteRSem) {
            while (true) {//确保当读取程序未启动时，再启动后只收到一次读取信号量
                if (sem_trywait(iter.second) != 0) {//先置零
                    break;
                }
            }
            sem_post(iter.second);//再加1
        }
    }

    return 0;
}

int ShareMemory::Pop(string &data, int &size) {
    int data_len = 0;
    int msg_num = -1;
    while (true) {
        sem_wait(m_semr);
        int num = *(int *) m_pShmAddr;
        data_len = *(int *) (m_pShmAddr + sizeof(int));
        if (msg_num != num) {//消息更改，将前面接收的置空
            if (msg_num >= 0) {
                Errorf("%s fail:  msg_num >= 0", __FUNCTION__);
            }
            msg_num = num;
            data.clear();
            data.shrink_to_fit();
            data = "";
        }

        string temp = m_pShmAddr + sizeof(int) * 2;
        data += temp;
        sem_post(m_semw);
        if (data_len <= data.length()) {
            break;
        }
    }
    size = data_len;
    return 0;
}

int ShareMemory::Clear(int addr_offset, int size) {
    if (addr_offset < 0) {// clear all
        memset(m_pShmAddr, 0, m_iShmSize);
    } else {
        memset(m_pShmAddr + addr_offset, 0, size);
    }
    return 0;
}

int ShareMemory::Close() {
    if (m_pShmAddr != nullptr) {
        if (shmdt(m_pShmAddr) == 0) {
            return 0;
        }
    }

    return -1;
}

int ShareMemory::Remove() {
    if (shmctl(m_iShmId, IPC_RMID, nullptr) < 0) {
        return -1;
    }

    return 0;
}

int ShareMemory::AddRemotePort(int remote_port) {
    //检查是否已存在
    if (m_vctRemoteRSem.find(remote_port) != m_vctRemoteRSem.end()) {
        return 0;
    }
    string temp = "shm_" + to_string(remote_port) + "_r";
    sem_t * temp_sem = sem_open(temp.c_str(), O_CREAT | O_RDWR, 0666, 0);
    if (temp_sem == SEM_FAILED) {
        Errorf("%s fail: sem_open m_semr error", __FUNCTION__);
        return -1;
    }
    m_vctRemoteRSem[remote_port] = temp_sem;
    return 0;
}

int ShareMemory::SetListenPort(int listen_port) {
    if (m_semr != nullptr) {
        return 0;
    }
    string temp = "shm_" + to_string(listen_port) + "_r";
    m_semr = sem_open(temp.c_str(), O_CREAT | O_RDWR, 0666, 0);
    if (m_semr == SEM_FAILED) {
        Errorf("%s fail: sem_open m_semr error", __FUNCTION__);
        return -1;
    }
    return 0;
}

int ShareMemory::SetThreshold(int threshold_size, int threshold_time) {
    return 0;
}



