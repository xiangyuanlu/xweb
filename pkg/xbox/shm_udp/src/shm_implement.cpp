#include <chrono>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <errno.h>
#include <stdlib.h>
#include <thread>

#include "shm_implement.h"

ShareMemory::ShareMemory(const string &operator_name) {
    m_iWriteOffset = 0;
    m_pShmAddr = nullptr;
    m_sOperatorName = operator_name;
}

ShareMemory::~ShareMemory() {
    if (m_iShmId >= 0) {
        Close();
    }
}

void ShareMemory::init() {
    m_iThresholdSize = 1024 * 20; //20K为一段
    m_iThresholdTimeMs = 500;//500ms

    m_iReadyPos = -1;
    m_iReadySize = 0;
    m_iLastTsMs = getMs();

    std::thread thrd_timeout(&ShareMemory::checkTimeout, this);
    thrd_timeout.detach();

}

int ShareMemory::SetOption(const string &shm_dir, int shm_file_id, int size) {
    m_sShmDir = shm_dir;
    m_iShmFileId = shm_file_id;
    m_iShmSize = size;

    return 0;
}

int ShareMemory::Open(/*bool read_only*/) {
    //获取共享内存的key
    m_key = ftok(m_sShmDir.c_str(), m_iShmFileId);
    if (m_key < 0) {
        cout << "ftok fail" << endl;
        return -1;
    }

    //创建或获取共享内存
    //if (read_only == false) {
    m_iShmId = shmget(m_key, m_iShmSize, IPC_CREAT | IPC_EXCL | 0666);//内存创建者拥有读写权限，其余用户创建的进程只能读取
    if (m_iShmId < 0) {
        cout << "create fail, try open" << endl;
        m_iShmId = shmget(m_key, m_iShmSize, IPC_CREAT);
    }
    if (m_iShmId < 0) {
        cout << "shmget fail" << endl;
        return -1;
    }

    //映射共享内存 到 进程内存
    m_pShmAddr = (char *) shmat(m_iShmId, nullptr, 0);
    if (m_pShmAddr == nullptr) {
        cout << "shmat fail" << endl;
        return -1;
    }

    init();
    return 0;
}

int ShareMemory::Push(const char *data, int size) {
    if (size > m_iShmSize) {
        cout << "push fail, size:" << size << " > " << m_iShmSize << endl;
        return -1;
    }
    std::lock_guard <std::mutex> guard(m_mutex);
    if (m_iReadyPos < 0) {
        m_iReadyPos = m_iWriteOffset;
    }
    if (m_iWriteOffset + size < m_iShmSize) {
        memcpy(m_pShmAddr + m_iWriteOffset, data, size);
    } else {
        memcpy(m_pShmAddr, data, size);
        m_iReadyPos = m_iWriteOffset = 0;
    }

    m_iWriteOffset += size;
    m_iReadySize += size;
    if (m_iReadySize < m_iThresholdSize) {
        return 0;
    }

    signalRemote();
    return 0;
}

int ShareMemory::Pop(char **data, int &size) {
    char buf[TEMP_BUF_SIZE] = {0};
    int recv_size = -1;
    if (m_udpServer.GetPort() < 0) {
        cout << "ShareMemory pop fail, port:" << m_udpServer.GetPort() << endl;
        return -1;
    }

    if (m_udpServer.RecvFrom((char *) buf, recv_size) < 0) {
        cout << "ShareMemory pop fail, m_udpServer recvfrom fail" << endl;
        return -1;
    }

    struct TShmSignal *msg = (struct TShmSignal *) buf;

    //再去相应数据

    *data = m_pShmAddr + msg->iStartPos;
    size = msg->iSize;

    if (size <= 0) {
        cout << "ShareMemory pop fail, size :" << size << endl;
        return -1;
    }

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
    for (auto &port : m_vctRemotePort) {
        if (port == remote_port) {
            return 0;
        }
    }

    m_vctRemotePort.push_back(remote_port);
    return 0;
}

int ShareMemory::SetListenPort(int listen_port) {
    if (m_udpServer.SetPort(listen_port) < 0) {
        cout << m_sOperatorName << " set port fail" << endl;
        return -1;
    }

    return 0;
}

int ShareMemory::SetThreshold(int threshold_size, int threshold_time) {
    m_iThresholdSize = threshold_size;
    m_iThresholdTimeMs = threshold_time;
    return 0;
}

int ShareMemory::getMs() {
    struct timeval tv;
    struct timezone tz;
    gettimeofday(&tv, &tz);
    return tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

void ShareMemory::signalRemote() {
    TShmSignal signal;
    signal.iStartPos = m_iReadyPos;
    signal.iSize = m_iReadySize;

    m_iReadySize = 0;
    m_iReadyPos = -1;
    m_iLastTsMs = getMs();//记录最后一次推送时间

    for (auto &port : m_vctRemotePort) {
        //只通知一次，不接收回复，避免造成阻塞
        UdpClient client("127.0.0.1", port);
        client.SendTo((char *) &signal, sizeof(signal));
    }
}

void ShareMemory::checkTimeout() {
    while (true) {
        if (m_iReadySize == 0) {//无可推送的数据
            usleep(100 * 1000);
            continue;
        }
        int delta_ms = getMs() - m_iLastTsMs;
        if (delta_ms < m_iThresholdTimeMs) { //时间点未达到
            usleep(10 * 1000);
            continue;
        }
        signalRemote();
    }
}