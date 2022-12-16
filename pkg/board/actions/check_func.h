#ifndef ACTIONS_CHECK_FUNC_H
#define ACTIONS_CHECK_FUNC_H

#include <vector>
#include <string>

using namespace std;
namespace xbrother {
    namespace action {

        unsigned short TwoHexCharToChar(char ch1, char ch2);

/**
构建连续的数组。例子：[0-2] 输出 {0,1,2}

@param  [in] value 配置项格式 [m-n]
@param [in] b_hex 配置项内 m和n类型 是否为16进制数据
@param [out] buf 生成的数组

@return  true,false
@see/@sa 其他符号的引用，只写写函数名即可，如在Login 函数中可以引用 Logout。如果需要同时引用多个其他标识符，可以连续写下多个，用逗号隔开。

@remark
*/
        void InvertUint8(unsigned char *DesBuf, unsigned char *SrcBuf);

        void InvertUint16(unsigned short *DesBuf, unsigned short *SrcBuf);

        bool make_array(const string &value, bool b_hex, std::vector<unsigned char> &buf);

        void CalcCheck(const string &func, const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf);

        void GetCRC(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf);

        void GetLRC(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf);

        void GetCheckSum(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf);

        void GetCheckSumHex(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf);

        void GetSum(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf);

        void GetSumLen1(const unsigned char *szString, int iStrLen, std::vector<unsigned char> &buf);

        void GetSum30(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf);

        void GetSM21(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf);

        void GetCRCSC(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf);

        void GetCRC16_CCITT(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf);

        void GetCRC16_CCITT_FALSE(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf);

        void GetCRC16_XMODEM(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf);

        void GetCRC16_X25(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf);

        void GetCRC16_MODBUS(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf);

        void GetCRC16_IBM(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf);

        void GetCRC16_MAXIM(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf);

        void GetCRC16_USB(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf);

        void GetSumComplement(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf);

        void GetSumOnesComplement(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf);
	
        void GetAsciiXor(const unsigned char *szString, int iStrLen, const string &endian, std::vector<unsigned char> &buf);
    } // namespace action
} // namespace xbrother
#endif //ACTIONS_CHECK_FUNC_H
