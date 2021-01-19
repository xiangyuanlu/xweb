#include "actions/check_func.h"
#include "com_io_manage.h"

using namespace xbrother::transfer;
using namespace xbrother::action;

#ifdef ARMV5_GLIBC
#define GPIO_SW1 "/sys/class/gpio/gpio37"
#define GPIO_SW2 "/sys/class/gpio/gpio38"
#define GPIO_SAI1 "/sys/class/gpio/gpio42"
#define GPIO_SAI2 "/sys/class/gpio/gpio43"
#define GPIO_SAI3 "/sys/class/gpio/gpio46"
#define GPIO_SAI4 "/sys/class/gpio/gpio47"
#define GPIO_EXPORT_FILE "/xbrother/app/export_gpio.sh"
#else
#define GPIO_SW1 "/sys/class/xbrother/gpio/uart1_sw"
#define GPIO_SW2 "/sys/class/xbrother/gpio/uart2_sw"
#endif

/*--------------------------------TtySManager---------------------------------------*/

TtySManager::TtySManager() {
    reset();
}

TtySManager::~TtySManager() {

}

void TtySManager::reset() {
    m_sMsg = "";
    m_sSendCodeType = "0";
    m_sRecvCodeType = "0";
    m_bIgnoreSpace = true;
    m_sStopBits = "1";
    m_sDataBits = "8";
    m_sBaudrate = "9600";
    m_sTimeout = "1000";
    m_sParity = "None";
    m_sFlowControl = "None";
    m_sCom = "/dev/ttyS1";
}

bool TtySManager::bindParam(const string &param) {
    reset();

    CJsonObject paramObj(param);
    string baudrate, databits, stopbits, parity, flow_control, timeout, send_code_type, recv_code_type, msg;
    if (!paramObj.Get("com", m_sCom))
        return false;
    if (!paramObj.Get("baudrate", m_sBaudrate))
        return false;
    if (!paramObj.Get("databits", m_sDataBits))
        return false;
    if (!paramObj.Get("stopbits", m_sStopBits))
        return false;
    if (!paramObj.Get("parity", m_sParity))
        return false;
    if (!paramObj.Get("flow_control", m_sFlowControl))
        return false;
    if (!paramObj.Get("timeout", m_sTimeout))
        return false;
    if (!paramObj.Get("ignore_space", m_bIgnoreSpace))
        return false;
    if (!paramObj.Get("send_code_type", m_sSendCodeType))
        return false;
    if (!paramObj.Get("recv_code_type", m_sRecvCodeType))
        return false;
    if (!paramObj.Get("msg", m_sMsg))
        return false;
    if (m_bIgnoreSpace == true)
        m_sMsg = String::Strip(m_sMsg, " ");

    CJsonObject checkObj;
    string check_type, check_start_byte, check_end_mark;
    if (!paramObj.Get("check", checkObj))
        return false;
    if (!checkObj.Get("type", m_sCheckType))
        return false;
    if (!checkObj.Get("start_byte", m_sCheckStartByte))
        return false;
    if (!checkObj.Get("end_mark", m_sCheckEndMark))
        return false;

    return true;
}

bool TtySManager::send(string &outputStr) {
    if (m_sMsg.size() == 0) {
        Errorf("send msg is empty");
        return false;
    }
    string sAddr = "13";
    int flow_control = 0;
    string param = "transfer=ComTransfer;";
    param += "com=" + m_sCom + ";";
    param += "baudrate=" + m_sBaudrate + ";";
    param += "timeout=" + m_sTimeout + ";";
    param += "addr=13;"; //该字段目前是出于无用处状态，可写为任意值
    param += "parity=" + m_sParity + ";";
    param += "databits=" + m_sDataBits + ";";
    param += "stopbits=" + m_sStopBits + ";";
    param += "flow_control=" + m_sFlowControl;

    ITransfer *transfer = CreateTransfer(param.c_str());
    if (transfer == nullptr) {
        Errorf("%s open fail", m_sCom.c_str());
        return false;
    }
    if (transfer->Connect() < 0) {
        Errorf("%s Connect fail", m_sCom.c_str());
        transfer->Close();
        Destory(transfer);
        return false;
    }
    transfer->Flush();

    char *pMsgSend;
    int sendLength = 0;
    if (m_sSendCodeType == "0") {
        sendLength = m_sMsg.size() / 2;
        pMsgSend = new char[sendLength];
        String::StringToHexIntArray(m_sMsg, pMsgSend);
    } else {
        sendLength = m_sMsg.size();
        pMsgSend = new char[sendLength];
        m_sMsg.copy(pMsgSend, sendLength, 0);
    }

    //开始校验 判断校验方式
    if (m_sCheckType.size() == 0) {
        Errorf("m_sCheckType is invalid");
        delete[]pMsgSend;
        return false;
    }
    std::vector<unsigned char> buf;
    char cCheck = m_sCheckType[0];
    switch (cCheck) {
        case '0':
            //无校验方式
            break;
        case '1':
            // XOR 异或
            break;
        case '2':
            //SUM 累加
            GetCheckSum((const unsigned char *) pMsgSend, sendLength, "L", buf);
            break;
        case '3':
            //CRC16 Modbus RTU
            GetCRC((const unsigned char *) pMsgSend, sendLength, "L", buf);
            break;
        case '4':
            //LRC Modbus ASCII
            GetLRC((const unsigned char *) pMsgSend, sendLength, "B", buf);
            break;
        default:
            Errorf("m_sCheckType:%s,invalid", m_sCheckType.c_str());
    }

    if (buf.size() != 0) {
        char *s = new char[sendLength + buf.size()];
        memcpy((unsigned char *) s, pMsgSend, sendLength);
        for (int i = 0; i < buf.size(); i++) {
            *(s + sendLength + i) = buf[i];
        }
        sendLength += buf.size();
        delete[] pMsgSend;
        pMsgSend = s;
    }
    if (m_sRecvCodeType == "0") {
        //输出编码方式 0--HEX  1--ASCII
        char *b = new char[sendLength * 3 + 1];
        String::ToHexString((unsigned char *) pMsgSend, sendLength, b, true);
        m_sMsg.clear();
        m_sMsg.append(b, 0, sendLength * 3);
        *(b + sendLength * 3) = '\0';
        delete b;
    }

    auto length = transfer->Send((const char *) pMsgSend, sendLength);
    delete[] pMsgSend;

    std::vector<unsigned char> recvBuf;
    while (true) {
        std::vector<unsigned char> tmp_buf;
        tmp_buf.resize(MAX_COM_RECV_LEN);
        int len = transfer->Recv((char *) &tmp_buf[0], MAX_COM_RECV_LEN);
        Errorf("len: %d", len);
        if (len <= 0) {
            break;
        }
        for(int i=0; i<len;++i) {
            recvBuf.push_back(tmp_buf[i]);
        }
        
    }
    Errorf("recvbufsize: %d", recvBuf.size());
    if (!recvBuf.empty()) {
        char *outBuf = new char[recvBuf.size() * 3 + 1];
        memset(outBuf, 0, recvBuf.size() * 3 + 1);
        for (int i = 0; i < recvBuf.size(); i++) {
            if (m_sRecvCodeType == "0") {
                sprintf(outBuf + 3 * i, "%02x ", recvBuf[i]);
            } else {
                sprintf(outBuf + 2 * i, "%02x", recvBuf[i]);
            }
        }
        outputStr = outBuf;
        outputStr = String::ToUpper(outputStr);
        transfer->Close();
        Destory(transfer);
        delete[] outBuf;
        return true;
    } else {
        Errorf("%s close", m_sCom.c_str());
        transfer->Close();
        Errorf("%s close finish", m_sCom.c_str());
        Destory(transfer);
        Errorf("%s Destory", m_sCom.c_str());
        return false;
    }
}

string TtySManager::getSendMsg() {
    return m_sMsg;
}

string TtySManager::getCom() {
    return m_sCom;
}

/*--------------------------------io manager-------------------------------------*/
ComIoManager *ComIoManager::m_pInstance = nullptr;

ComIoManager::ComIoManager() {

}

ComIoManager::~ComIoManager() {

}

void ComIoManager::Bind(const string &config_file) {
    m_sConfigFilePath = config_file;
    CJsonObject jsonParser;
    ReadComAiModesFromFile();
    auto iter = m_mapCom2Mode.begin();
    for (; iter != m_mapCom2Mode.end(); iter++) {
        ChangeComMode(iter->first, iter->second);
    }
}

bool ComIoManager::ReadComAiModesFromFile() {
    m_mapAi2Mode.clear();
    CJsonObject jsonParser;
    if (!jsonParser.ParseFile(m_sConfigFilePath)) {
        Errorf("bind io select.json fail:%s", m_sConfigFilePath.c_str());
        return false;
    }

    auto getAiMode = [&](const string &aiN) {
        string mode;
        if (!jsonParser.Get(aiN, mode)) {
            m_mapAi2Mode[aiN] = "0";
            return;
        }
        m_mapAi2Mode[aiN] = mode;
    };

    getAiMode("AI1");
    getAiMode("AI2");
    getAiMode("AI3");
    getAiMode("AI4");

    auto getComMode = [&](const string &comN) {
        string mode;
        if (!jsonParser.Get(comN, mode)) {
            m_mapCom2Mode[comN] = "0";
            return;
        }
        m_mapCom2Mode[comN] = mode;
    };

    getComMode("COM1");
    getComMode("COM2");
    return true;
}

string ComIoManager::AiMode(const string &ai) {
    if (m_mapAi2Mode.find(ai) == m_mapAi2Mode.end()) {
        return "0";
    }
    return m_mapAi2Mode[ai];
}

bool ComIoManager::WriteAiMode(const string &ai, const string &mode) {
    CJsonObject jsonParser;
    jsonParser.ParseFile(m_sConfigFilePath);
    jsonParser.Set(ai, mode);
    jsonParser.SaveFile(m_sConfigFilePath);
#ifdef ARMV5_GLIBC
    string strCmd;
    string strAiPath;
    if(ai == "AI1"){
        strAiPath = string(GPIO_SAI1) + "/value";
    } else if (ai == "AI2"){
        strAiPath = string(GPIO_SAI2) + "/value";
    } else if (ai == "AI3"){
        strAiPath = string(GPIO_SAI3) + "/value";
    } else if (ai == "AI4"){
        strAiPath = string(GPIO_SAI4) + "/value";
    }
    //设置文件系统引脚
    strCmd = "echo " + mode + " > " + strAiPath;
    Infof("%s \n",strCmd.c_str());
    Shell::ExecCmdWithoutResult(strCmd);
    //写入系统初始化的脚本（用于保存至下次启动）
    strCmd = "sed -i -e 's@echo . > " + strAiPath + "@echo " + mode + " > " + strAiPath + "@g' " + string(GPIO_EXPORT_FILE);
    Infof("%s \n",strCmd.c_str());
    Shell::ExecCmdWithoutResult(strCmd);
#endif
    return true;
}

string ComIoManager::ComMode(const string &com) {
    if (m_mapCom2Mode.find(com) == m_mapCom2Mode.end()) {
        return "0";
    }
    return m_mapCom2Mode[com];
}

string ComIoManager::ReadComMode(const string &com) {
    string cmd;
    if (com == "COM1") {
        cmd = "cat " + string(GPIO_SW1) + "/value";
    } else if (com == "COM2") {
        cmd = "cat " + string(GPIO_SW2) + "/value";
    } else {
        Errorf("ReadComMode com:%s error", com.c_str());
        return "0";
    }
    string mode;
    Shell::ExecCmdWithResultNoEndl(cmd, mode);
    return mode;
}

bool ComIoManager::WriteComMode2File(const string &com, const string &mode) {
    CJsonObject jsonParser;
    jsonParser.ParseFile(m_sConfigFilePath);
    jsonParser.Set(com, mode);
    jsonParser.SaveFile(m_sConfigFilePath);

#ifdef ARMV5_GLIBC
    string strCmd;
    string strComPath;
    if(com == "COM1"){
        strComPath = string(GPIO_SW1) + "/value";
    } else if (com == "COM2"){
        strComPath = string(GPIO_SW2) + "/value";
    }
    //写入系统初始化的脚本（用于保存至下次启动）
    strCmd = "sed -i -e 's@echo . > " + strComPath + "@echo " + mode + " > " + strComPath + "@g' " + string(GPIO_EXPORT_FILE);
    Shell::ExecCmdWithoutResult(strCmd);
#endif
    return true;
}

bool ComIoManager::ChangeComMode(const string &com, const string &mode) {
    string cmd;
    if (com == "COM1") {
        cmd = "echo " + mode + " > " + GPIO_SW1 + "/value";
    } else if (com == "COM2") {
        cmd = "echo " + mode + " > " + GPIO_SW2 + "/value";
    } else {
        return false;
    }

    m_mapCom2Mode[com] = mode;
    Shell::ExecCmdWithoutResult(cmd.c_str());

    WriteComMode2File(com, mode);
    return true;
}
