#include "actions/check_func.h"
#include "com_io_manage.h"
#include "common/com.h"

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

bool TtySManager::BindParam(const string &param) {
    reset();

    CJsonObject paramObj(param);
    string baudrate, databits, stopbits, parity, flow_control, timeout, send_code_type, recv_code_type, msg;
    bool ret = paramObj.Get("com", m_sCom);
    ret &= paramObj.Get("baudrate", m_sBaudrate);
    ret &= paramObj.Get("databits", m_sDataBits);
    ret &= paramObj.Get("stopbits", m_sStopBits);
    ret &= paramObj.Get("parity", m_sParity);
    ret &= paramObj.Get("flow_control", m_sFlowControl);
    ret &= paramObj.Get("timeout", m_sTimeout);
    ret &= paramObj.Get("ignore_space", m_bIgnoreSpace);
    ret &= paramObj.Get("send_code_type", m_sSendCodeType);
    ret &= paramObj.Get("recv_code_type", m_sRecvCodeType);
    ret &= paramObj.Get("msg", m_sMsg);
    if (!ret) {
        Errorf("%s parse fail", __FUNCTION__);
        return false;
    }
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

bool TtySManager::Send(string &outputStr) {
    if (m_sMsg.size() == 0) {
        Errorf("send msg is empty");
        return false;
    }
    if (File::IsUsed(m_sCom)) {
        int xboard_id = Shell::ProcessId("\"xboard -f\"");
            string res;
            Shell::ExecCmdWithResultOriginal("fuser " + m_sCom, res);
            if (String::Contain(res, to_string(xboard_id))) {
                //Errorf("%s it is xboard use %s", __FUNCTION__, mapTransfer["com"].c_str());
            }else {
                Errorf("TtySManager send fail: com %s is working", m_sCom.c_str());
                return false;
            }
    }

    string sAddr = "13";
    int flow_control = 0;
    map<string, int> map_flowcontrol, map_parity;
    map_flowcontrol["None"] = 0;
    map_flowcontrol["XON/XOFF"] = 1;
    map_flowcontrol["DTR/DSR"] = 2;
    map_flowcontrol["RTS/CTS"] = 2;
    map_parity["None"] = 0;
    map_parity["Odd"] = 1;
    map_parity["Even"] = 2;
    map_parity["Mark"] = 3;
    map_parity["Space"] = 4;

    Com com(m_sCom, String::DecStringToInt(m_sBaudrate),
            map_parity[m_sParity], "12", String::DecStringToInt(m_sDataBits),
            String::DecStringToInt(m_sStopBits), map_flowcontrol[m_sFlowControl], String::DecStringToInt(m_sTimeout));

    int ret = com.Connect();
    if (ret < 0) {
        Errorf("com %s open fail", m_sCom.c_str());
        return false;
    }
    com.Flush();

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
        com.Close();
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
        String::ToHexCharArray((unsigned char *) pMsgSend, sendLength, b, true);

        m_sMsg.clear();
        m_sMsg.append(b, 0, sendLength * 3);
        *(b + sendLength * 3) = '\0';
        delete b;
    }

    auto length = com.Send((const char *) pMsgSend, sendLength);
    delete[] pMsgSend;

    std::vector<unsigned char> recvBuf;
    while (true) {
        std::vector<unsigned char> tmp_buf;
        tmp_buf.resize(MAX_COM_RECV_LEN);
        int len = com.Recv((char *) &tmp_buf[0], MAX_COM_RECV_LEN);
        Errorf("len: %d", len);
        if (len <= 0) {
            break;
        }
        for(int i = 0; i < len; ++i) {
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
        com.Close();
        delete[] outBuf;
        return true;
    } else {
        com.Close();
        Errorf("%s close finish", m_sCom.c_str());
        return false;
    }
}

string TtySManager::GetSendMsg() {
    return m_sMsg;
}

string TtySManager::GetCom() {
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
