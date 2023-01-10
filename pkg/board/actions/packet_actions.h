#ifndef ACTIONS_PACKET_ACTIONS_H
#define ACTIONS_PACKET_ACTIONS_H

#include <string>
#include <vector>
#include <unordered_map>
#include <memory>

#include "lib/drivers/binary/actions.h"
#include "lib/drivers/binary/packet.h"
#include "lib/drivers/binary/packet_value.h"

using namespace std;
using namespace xbrother::binary_driver;

namespace xbrother {
    namespace action {
        class ValidateAction : public IPacketAction {
        public:
            ValidateAction(const std::vector<string> &params);

            void setParams(const std::vector<string> &params);

            int Do(const Packet &packet, const unordered_map<string, string> &params, PacketValue *pv) override;

        private:
            unordered_map<string, bool> fields_;
        };

        class LenAction : public IPacketAction {
        public:
            LenAction(const std::vector<string> &params);

            void setParams(const std::vector<string> &params);

            int Do(const Packet &packet, const unordered_map<string, string> &params, PacketValue *pv) override;

        private:
            double rate_;
            string field_;
            std::vector<string> relation_fields_;
        };

        class CheckAction : public IPacketAction {
        public:
            explicit CheckAction(const std::vector<string> &params);

            bool setParams(const std::vector<string> &params);

            int Do(const Packet &packet, const unordered_map<string, string> &params, PacketValue *pv) override;

        private:
            int pos_;
            int len_;
            string func_;
            string star_;
            string end_;
            string field_;
            //mode 0 calc 1 check
            unsigned char mode_;
            string endian_;
        };
//"type=len;field=len;relation_field=data;func_source=action;func="

        enum ActionCalcType {
            ACTION_T_LEN, ACTION_T_VALUE
        };
        enum ActionFuncSource {
            ACTION_F_LOCAL, ACTION_F_ENCODE, ACTION_F_DECODE
        };

        typedef struct CalcParam {
            ActionCalcType calc_type;
            double rate;
            string field_name;
            std::vector<string> relation_fields;
            ActionFuncSource func_source;
            string func_name;
            string func_params;
        } CalcParam;

        class UpdateFieldAction : public IPacketAction {
        public:
            explicit UpdateFieldAction(const std::vector<string> &params);

            void setParams(const std::vector<string> &params);

            int Do(const Packet &packet, const unordered_map<string, string> &params, PacketValue *pv) override;

            int calc_len(int index, const shared_ptr<CalcParam> &calc_info, const Packet &packet, PacketValue *pv);

        private:
            unordered_map<string, shared_ptr<CalcParam>> calc_len_fields_;
        };

    } // namespace action
} // namespace xbrother
#endif //ACTIONS_PACKET_ACTIONS_H
