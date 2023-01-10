#ifndef XBROTHER_SPOT_INFO_H
#define XBROTHER_SPOT_INFO_H

#include <string>
#include <memory>
#include <vector>

#include "Poco/Dynamic/Var.h"

#include "lib/types/spot.h"
#include "template/templateManage.h"
#include "lib/types/publisher.h"
#include "converter/converter_create.h"

using namespace std;

namespace xbrother {
    namespace equipment {
        class ISpotParser;

        typedef struct SpotInfo {
            XbrotherStatus status;
            XbrotherSpotType spot_type;
            XbrotherValueType value_type;
            int id;
            int command_id;
            float quality;
            double rate;
            bool can_publish;
            int64_t timestamp;
            string resource_id;
            string name;
            string parse_func;
            string parse_param;
            shared_ptr<xbrother::convert::converter> converter_;
	    Poco::Dynamic::Var last_value;
            Poco::Dynamic::Var value_upperlimit;
            Poco::Dynamic::Var value_lowerlimit;
            float last_ff;

            SpotInfo() :
                    last_ff(0),
                    id(0),
                    can_publish(true),
                    quality(100.00),
                    status(XbrotherStatus::Normal),
                    spot_type(XbrotherSpotType::SAnalog),
                    value_type(XbrotherValueType::VFloat),
                    rate(1.00),
                    timestamp(0),
                    command_id(0),
                    converter_(nullptr) {

            }
        } SpotInfo;

        class Spot : public xbrother::publisher::ISpotInfo {
        public:
            Spot();

            ~Spot();

            const shared_ptr<SpotInfo> &getInfo() const;

            string GetResource();

            string GetName() override;

            int GetID();

            string GetValue();

            string GetConvertValue();

            uint8_t GetStatus();

            float GetQuality();

            int64_t GetTimestamp();

            int GetCommandID() override;

            void ParseData(const std::vector<unsigned char> &buf, string &log);

            void ParseData(const unsigned char *buf, int buf_len, string &log);

            void setParser(const shared_ptr<ISpotParser> &parser);

            bool SetInfo(const string &board_resourceID, xbrother::Spot &template_spot, bool collect_flag);

            void GetLimit(Poco::Dynamic::Var &upper_limit, Poco::Dynamic::Var &lower_limit); //获取上下限
            void SetLimit(Poco::Dynamic::Var upper_limit, Poco::Dynamic::Var lower_limit); //设置上下限
            void ResetLimit(); //复位上下限

        private:
            shared_ptr<SpotInfo> info_;
            shared_ptr<ISpotParser> parser_;
        };

/*
 * func: Bit(1) parse_func :Bit parse_param:1
 */
/**
分解出 解析函数 的 函数名 和 参数 。

@param  [in] func 解析函数内容
@param [out] parse_func 解析函数名称
@param [out] parse_param 解析函数参数

@return  无
@see/@sa 其他符号的引用，只写写函数名即可，如在Login 函数中可以引用 Logout。如果需要同时引用多个其他标识符，可以连续写下多个，用逗号隔开。

@remark  备注
*/
        void SplitParseFunc(const string &func, string &parse_func, string &parse_param);

/**
生成转换函数实例。

@param  [in] spot_id 测点id
@param [in] converter_code 转换函数内容
@param [in] templateData 模板数据

@return  xbrother::convert::converter
@see/@sa 其他符号的引用，只写写函数名即可，如在Login 函数中可以引用 Logout。如果需要同时引用多个其他标识符，可以连续写下多个，用逗号隔开。

@remark  备注
*/
        shared_ptr<xbrother::convert::converter>
        CreateConverter(int spot_id, const string &converter_code, const shared_ptr<xbrother::templateManage> &templateData);
    } //namespace equipment
} // namespace xbrother

#endif //XBROTHER_SPOT_INFO_H
