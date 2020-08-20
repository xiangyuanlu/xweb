#ifndef XWEB_WORK_COM_IO_MANAGE_H
#define XWEB_WORK_COM_IO_MANAGE_H

#include "../utils.h"
#include "transfer/transfer.h"

using namespace xbrother::transfer;

/*ttyS0为调试打印串口。
 * ttyS1-ttyS2默认为 RS485 接口,可通过操作gpio脚切换为 RS232。
 *ttyS3-ttyS10为RS485 接口。
*/
class TtySManager {
public:
    TtySManager();

    TtySManager(const TtySManager &) = delete;

    TtySManager &operator=(const TtySManager &) = delete;

    ~TtySManager();

    E_ERROR bindParam(const string &param);

    E_ERROR send(string &outputStr);

    string getSendMsg();

    string getCom();

private:
    void reset();

private:
    string m_sCom;
    string m_sBaudrate;
    string m_sDataBits;
    string m_sStopBits;
    string m_sParity;
    string m_sFlowControl;
    string m_sTimeout;
    string m_sSendCodeType;
    string m_sRecvCodeType;
    bool m_bIgnoreSpace;
    string m_sMsg;
    string m_sCheckType;
    string m_sCheckStartByte;
    string m_sCheckEndMark;
};

class ComIoManager {
public:
    static ComIoManager *GetInstance() {
        if (m_pInstance != nullptr) {
            return m_pInstance;
        }
        m_pInstance = new ComIoManager();
        return m_pInstance;
    }

    void Bind(const string &config_file);

    ComIoManager(const ComIoManager &) = delete;

    ComIoManager &operator=(const ComIoManager &) = delete;

    E_ERROR readComAiModesFromFile();

    string aiMode(const string &ai);

    E_ERROR writeAiMode(const string &ai, const string &mode);

    string comMode(const string &com);

    string readComMode(const string &com);

    E_ERROR writeComMode2File(const string &com, const string &mode);

    E_ERROR ChangeComMode(const string &com, const string &mode);

private:
    static ComIoManager *m_pInstance;

    ComIoManager();

    ~ComIoManager();

private:
    string m_sConfigFilePath;
    map<string, string> m_mapDi2Mode;
    map<string, string> m_mapAi2Mode; //mode 0-电压型 1-电流型
    map<string, string> m_mapCom2Mode; //mode 0-RS485 1-RS232
};

#endif //XWEB_WORK_COM_IO_MANAGE_H
