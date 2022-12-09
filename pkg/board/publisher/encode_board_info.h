#ifndef XBOARD2_ENCODE_BORAD_INFO_H
#define XBOARD2_ENCODE_BORAD_INFO_H

#include "ipush.h"
#include <string>
using namespace std;
namespace xbrother{
    namespace pub{
        class encodeBoradInfo{
        public:
            static string encodeJson(const xbrother::pub::boradInfo &info, const xbrother::pub::spotInfo &spots);

            static bool encodeAMQP(const xbrother::pub::boradInfo &info, const xbrother::pub::spotInfo &spots, bool v3, string &outData);
#ifdef SHM
            static bool encodeMsg2ProtoBuf(const shared_ptr<pub::boardMsg> &bMsg, string &outData);
            static bool encodeProtoBuf(const xbrother::pub::boradInfo &info, const xbrother::pub::spotInfo &spots, string &outData);
#endif
        };
    }
}

#endif //XBOARD2_ENCODE_BORAD_INFO_H
