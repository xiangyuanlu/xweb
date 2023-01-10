#ifndef XBROTHER_SPOT_H
#define XBROTHER_SPOT_H

#include <string>
#include "common/log.h"

using namespace std;

namespace xbrother {
    class Globalconf {
    public:
        static Globalconf* Inst() {
            static Globalconf instance;
            return &instance;
        }
        void SetInterval(int interval) {
            pub_interval_ = interval;
        }
        int GetInterval() {
            return pub_interval_;
        }
        void SetLimitspath(string path) {
            per_limitspath_ = path;
            Errorf("set limits path: %s", per_limitspath_.c_str());
        }
        string GetLimitspath() {
            Errorf("get limits path: %s", per_limitspath_.c_str());
            return per_limitspath_;
        }
    private:
        Globalconf(){};
        ~Globalconf(){};
    private:
        int pub_interval_;
        string per_limitspath_;
    };

enum XbrotherStatus : unsigned char {
  //ConnectError: 从100开始，避免冲刷下游的错误码
  CommunicationError, Normal, Higher, AbnormalValue, Lower, ErrorData, Confirm, Event, StopCollect = 30, ConnectError = 100, SendError, RecvError, RecvTimeout, DecodeError, VerifyError, ConvertError, NoParserError, DataError
};

enum XbrotherValueType : unsigned char {
  VInt = 1, VFloat, VString
};

//1：参数（analog），2：状态(digit)，3：控制(control)，4：告警(alarm)，5：配置(config)
enum XbrotherSpotType : unsigned char {
  SAnalog = 1, SDigit, SControl, SAlarm, SConfig
};

} // namespace xbrother
#endif //XBROTHER_SPOT_H
