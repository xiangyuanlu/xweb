#include "local_func.h"

#include "check_func.h"

namespace xbrother {
    namespace action {

        int CalcLenFunc(const string &name, const unsigned char *data, int len) {
            if (data == nullptr)
                return -1;
            if (name == "LecsLen") {
                return LecsLenDecode(data, len);
            }

            if (name == "LecsLenEx") {
                return LecsLenDecodeEx(data, len);
            }

            return -1;
        }

        void CalcValueFunc(const string &name, int data, std::vector<unsigned char> &buf) {
            if (name == "LecsLen") {
                return LecsLenEncode(data, buf);
            }
        }

        int LecsLenDecode(const unsigned char *data, int len) {
            if (len != 4) {
                return -1;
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
                return -1;

            return (b_byte & 0x0F) * 256 + l_byte;
        }

        int LecsLenDecodeEx(const unsigned char *data, int len) {
            if (len != 4) {
                return -1;
            }
            unsigned short b_byte = 0;
            unsigned short l_byte = 0;
            b_byte = TwoHexCharToChar(data[0], data[1]);
            l_byte = TwoHexCharToChar(data[2], data[3]);

            return (b_byte & 0x0F) * 256 + l_byte;
        }

        void LecsLenEncode(int data, std::vector<unsigned char> &buf) {
            unsigned char l_byte = data & 0xFF;
            unsigned char b_byte = (data & 0xFF00) >> 8;
            unsigned char check = 0;
            check = (b_byte & 0x0F) + (l_byte >> 4) + (l_byte & 0x0F);
            check = (~(check % 16) + 1) & 0x0F;

            buf.resize(4);
            buf[0] = check > 9 ? check + 0x37 : check + 0x30;
            buf[1] = (b_byte & 0x0F) > 9 ? (b_byte & 0x0F) + 0x37 : (b_byte & 0x0F) + 0x30;
            buf[2] = (l_byte >> 4) > 9 ? (l_byte >> 4) + 0x37 : (l_byte >> 4) + 0x30;
            buf[3] = (l_byte & 0x0F) > 9 ? (l_byte & 0x0F) + 0x37 : (l_byte & 0x0F) + 0x30;
        }

    } // namespace action
} // namespace xbrother
