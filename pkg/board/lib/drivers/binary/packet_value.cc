#include "packet_value.h"

#include "common/log.h"
#include "lib/util/byte_to_hex.h"

namespace xbrother {
    namespace binary_driver {
        PacketValue::PacketValue(int fieldCount) :
                fields_value_(fieldCount),
                hex_("") {

        }

        PacketValue::~PacketValue() {
            fields_value_.clear();
        }

        bool PacketValue::SetFieldValue(int index, std::vector<byte> &value) {
            if (fields_value_.size() <= (unsigned int)index) {
                Errorf("set field value failed: index(%d) filed count(%d)", index, fields_value_.size());
                return false;
            }
            if (value.size() != fields_value_[index].size()) {
                fields_value_[index].resize(value.size());
            }
            for (unsigned int i = 0; i < value.size(); i++) {
                fields_value_[index][i] = value[i];
            }
            fields_value_[index].shrink_to_fit();
            return true;
        }

        bool PacketValue::SetFieldValue(int index, const byte *value, int len) {
            if (fields_value_.size() <= (unsigned int)index) {
                Errorf("set field value failed: index(%d) filed count(%d)", index, fields_value_.size());
                return false;
            }
            if ((unsigned int)len != fields_value_[index].size()) {
                fields_value_[index].resize(len);
            }
            for (int i = 0; i < len; i++) {
                fields_value_[index][i] = value[i];
            }
            return true;
        }

        int PacketValue::GetFieldValue(int index, std::vector<byte> &value) {
            if (fields_value_.size() <= (unsigned int)index) {
                Errorf("get field value failed: index(%d) filed count(%d)", index, fields_value_.size());
                return 0;
            }
            value.assign(fields_value_[index].begin(), fields_value_[index].end());
            return fields_value_[index].size();
        }


        int PacketValue::GetFieldValueLen(int index) {
            if (fields_value_.size() <= (unsigned int)index || index < 0) {
                return 0;
            }
            if (auto_len_fields_.find(index) != auto_len_fields_.end()) {
                return auto_len_fields_[index];
            }
            if (fields_len_.find(index) != fields_len_.end()) {
                return fields_len_[index];
            }
            return fields_value_[index].size();
        }


        void PacketValue::UpdatePacketValue() {
            value_.clear();
            hex_.clear();
            for (auto &item : fields_value_) {
                value_.insert(value_.end(), item.begin(), item.end());
            }
            hex_ = xbrother::util::ByteToHexBlank(value_);
        }

        void PacketValue::SetPacketValue(const std::vector<byte> &buf) {
            SetPacketValue(buf.data(), buf.size());
        }

        void PacketValue::SetPacketValue(const byte *buf, int len) {
            clear();
            if (buf == nullptr || len < 1) {
                return;
            }
            if (value_.size() != (unsigned int)len) {
                value_.resize(len);
            }
            for (int i = 0; i < len; i++) {
                value_[i] = buf[i];
            }
            value_.shrink_to_fit();
            hex_ = xbrother::util::ByteToHexBlank(value_);
        }

        bool PacketValue::empty() {
            return value_.empty();
        }

        void PacketValue::ResetFieldValue() {
            for (unsigned int i = 0; i < fields_value_.size(); i++) {
                fields_value_[i].clear();
                fields_value_[i].shrink_to_fit();
            }
        }

        int PacketValue::GetPacketValue(std::vector<byte> &buf) {
            buf.assign(value_.begin(), value_.end());
            return value_.size();
        }

        int PacketValue::GetPacketValue(byte *buf, int len) {
            if (buf == nullptr || len < 1)
                return value_.size();
            for (unsigned int i = 0; i < (value_.size() < (unsigned int)len ? value_.size() : (unsigned int)len); i++) {
                buf[i] = value_[i];
            }
            return value_.size();
        }

        void PacketValue::AddPacketValue(const std::vector<byte> &buf) {
            value_.insert(value_.end(), buf.begin(), buf.end());
            hex_ = xbrother::util::ByteToHexBlank(value_);
        }

        int PacketValue::len() {
            return value_.size();
        }

        const string &PacketValue::getHex() const {
            return hex_;
        }

        void PacketValue::AddAutoLenField(int index) {
            auto_len_fields_[index] = -1;
        }

        void PacketValue::SetAutoLenFieldLen(int index, int len) {
            if (auto_len_fields_.find(index) != auto_len_fields_.end()) {
                auto_len_fields_[index] = len;
            }
        }

        void PacketValue::clear() {
            value_.clear();
            hex_.clear();
            for (auto &item : auto_len_fields_) {
                item.second = -1;
            }
        }

        bool PacketValue::CompareFieldValue(int index, const std::vector<byte> &data) {
            if (index < 0 || (unsigned int)index >= fields_value_.size())
                return false;
            bool ret = (fields_value_[index] == data);
            if (!ret) {
                Errorf("CompareFieldValue(%d) calc data:", index);
                for (auto &d : data) {
                    Errorf("  %02X", d);
                }
                Errorf("CompareFieldValue field value:");
                for (auto &d : fields_value_[index]) {
                    Errorf("  %02X", d);
                }
            }
            return ret;
        }

        bool PacketValue::DynamicPacket() {
            return !auto_len_fields_.empty();
        }

        void PacketValue::SetFieldLen(int index, int len) {
            if (index < 0 || (unsigned int)index >= fields_value_.size()) {
                return;
            }
            fields_len_[index] = len;
        }

    } // namespace binary_driver
} // namespace xbrother