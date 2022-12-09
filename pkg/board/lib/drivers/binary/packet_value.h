#pragma once

#include <map>
#include <vector>

#include "field.h"
using namespace std;
namespace xbrother {
    namespace binary_driver {
        class PacketValue {
        public:
            PacketValue(int fieldCount);

            ~PacketValue();

            bool empty();

            void clear();

            int len();

            bool DynamicPacket();

            void ResetFieldValue();

            void AddAutoLenField(int index);

            void SetAutoLenFieldLen(int index, int len);

            void SetFieldLen(int index, int len);

            bool SetFieldValue(int index, std::vector<byte> &value);

            bool SetFieldValue(int index, const byte *value, int len);

            int GetFieldValue(int index, std::vector<byte> &value);

            int GetFieldValueLen(int index);

            bool CompareFieldValue(int index, const std::vector<byte> &data);

            void UpdatePacketValue();

            void SetPacketValue(const std::vector<byte> &buf);

            void SetPacketValue(const byte *buf, int len);

            void AddPacketValue(const std::vector<byte> &buf);

            int GetPacketValue(std::vector<byte> &buf);

            int GetPacketValue(byte *buf, int len);

            const string &getHex() const;

        private:
            std::vector<std::vector<byte>> fields_value_; //数据域的值
            std::vector<byte> value_; //组包数据
            string hex_;
            map<int, int> auto_len_fields_; //变长数据域
            map<int, int> fields_len_; //外部设置的长度
        };

    } // namespace binary_driver
} // namespace xbrother
