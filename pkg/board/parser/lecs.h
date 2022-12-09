#ifndef XBOARD2_LECS_H
#define XBOARD2_LECS_H

#include <vector>
#include <string>
#include "parser.h"
#include "parser_func_manage.h"
#include "parser_helper.h"
#include "common/log.h"
#include "lib/util/strings.h"
#include "lib/types/error_code.h"
#include <sstream>
#include <iostream>
namespace xbrother
{
    namespace parser
    {
        class LecsParser
        {
        public:
            static int SDecToHEX(const param &value, const extParams &params, result &result)
            {
                int64_t tempValue = 0;
                try
                {
                    tempValue = stoi(value);
                }
                catch (const std::exception &e)
                {
                    std::cerr << e.what() << '\n';
                    return P_FUNC_DATA_ERROR;
                }
                //转16进制字符串
                stringstream ss;
                ss << std::hex << tempValue;
                string hexValue = "";
                ss >> hexValue;
                //提取字节长度
                auto ps = xbrother::util::Split(",", params);
                auto num = xbrother::util::Split(")", ps[1]);
                int Len = 0;
                try
                {
                    Len = stoi(num[0]);
                }
                catch (const std::exception &e)
                {
                    std::cerr << e.what() << '\n';
                    return P_FUNC_DATA_ERROR;
                }
                if (Len == 0)
                {
                    return P_FUNC_DATA_ERROR;
                }
                //长度不足补0
                if (hexValue.size() < Len)
                {
                    for (int i = 0; i < Len - hexValue.size(); i++)
                    {
                        result.push_back(0x30);
                    }
                }

                for (auto c : hexValue)
                {
                    if (c > 65)
                    {
                        c = c - 32;
                    }

                    result.push_back(c);
                }

                return 0;
            }
            static int ELecsLen(const param &value, const extParams &params, result &result)
            {
                int data = xbrother::util::Stoi<int>(value.c_str());
                unsigned char l_byte = data & 0xFF;
                unsigned char b_byte = (data & 0xFF00) >> 8;
                unsigned char check = 0;
                check = (b_byte & 0x0F) + (l_byte >> 4) + (l_byte & 0x0F);
                check = (~(check % 16) + 1) & 0x0F;
                result.resize(4);
                result[0] = check > 9 ? check + 0x37 : check + 0x30;
                result[1] = (b_byte & 0x0F) > 9 ? (b_byte & 0x0F) + 0x37 : (b_byte & 0x0F) + 0x30;
                result[2] = (l_byte >> 4) > 9 ? (l_byte >> 4) + 0x37 : (l_byte >> 4) + 0x30;
                result[3] = (l_byte & 0x0F) > 9 ? (l_byte & 0x0F) + 0x37 : (l_byte & 0x0F) + 0x30;
                return 0;
            }

            static int DLecsLen(const bytes &data, const extParams &params, commResult &result)
            {
                if (data.size() != 4)
                {
                    result = P_FUNC_DATA_LEN;
                }
                unsigned char check = 0;
                unsigned short sum = 0;
                unsigned short b_byte = 0;
                unsigned short l_byte = 0;
                b_byte = TwoHexCharToChar(data[0], data[1]);
                l_byte = TwoHexCharToChar(data[2], data[3]);
                sum = b_byte >> 4;
                check = (b_byte & 0x0F) + (l_byte >> 4) + (l_byte & 0x0F);
                check = (~(check % 16) + 1) & 0x0F;
                if (check != sum)
                    return P_FUNC_DATA_ERROR;
                result = (b_byte & 0x0F) * 256 + l_byte;
                return 0;
            }
        };

        class LecsParserByte
        {
        public:
            static int ELecsLen(const param &value, const extParams &params, result &result)
            {
                int data = xbrother::util::Stoi<int>(value.c_str());
                unsigned char l_byte = data & 0xFF;
                unsigned char b_byte = (data & 0xFF00) >> 8;
                //unsigned char l_byte = data & 0x0F;
                //unsigned char b_byte = (data & 0xF0) >> 4;
                unsigned char check = 0;
                check = (b_byte & 0x0F) + (l_byte >> 4) + (l_byte & 0x0F);
                check = (~(check % 16) + 1) & 0x0F;
                //result.resize(4);
                result.resize(2);
                b_byte |= check;
                b_byte = b_byte << 4;
                result[0] = b_byte;
                result[1] = l_byte;
                return 0;
            }

            static int DLecsLen(const bytes &data, const extParams &params, commResult &result)
            {
                if (data.size() != 2)
                {
                    return P_FUNC_DATA_LEN;
                }
                unsigned char check = 0;
                unsigned short sum = 0;
                unsigned short b_byte = 0;
                unsigned short l_byte = 0;
                //b_byte = TwoHexCharToChar(data[0], data[1]);
                //l_byte = TwoHexCharToChar(data[2], data[3]);
                b_byte = data[0];
                l_byte = data[1];
                sum = b_byte >> 4;
                check = (b_byte & 0x0F) + (l_byte >> 4) + (l_byte & 0x0F);
                check = (~(check % 16) + 1) & 0x0F;
                if (check != sum)
                    return P_FUNC_DATA_ERROR;
                result = (b_byte & 0x0F) * 256 + l_byte;
                return 0;
            }
        };
    }

}
#endif //XBOARD2_LECS_H
