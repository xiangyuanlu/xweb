#include <memory>
#include <time.h>
#include "Poco/NumberFormatter.h"
#include "template/label.h"
#include "spot_parser.h"
#include "spot_info.h"

namespace xbrother
{
    namespace equipment
    {
        Spot::Spot() : info_(make_shared<SpotInfo>()) {}

        Spot::~Spot() {}

        const shared_ptr<SpotInfo> &Spot::getInfo() const
        {
            return info_;
        }

        string Spot::GetResource()
        {
            return info_->resource_id;
        }

        int Spot::GetID()
        {
            return info_->id;
        }

        string Spot::GetValue()
        {
            //TODO 停止采集时返回的值
            if (info_->status != XbrotherStatus::Normal && info_->resource_id[0] != 'd')
            {
                return "-";
            }
            return info_->last_value.toString();
        }

        string Spot::GetConvertValue()
        {
            return info_->last_value.toString();
        }

        uint8_t Spot::GetStatus()
        {
            return info_->status;
        }

        float Spot::GetQuality()
        {
            return info_->quality;
        }

        int64_t Spot::GetTimestamp()
        {
            return info_->timestamp;
        }

        void Spot::setParser(const shared_ptr<ISpotParser> &parser)
        {
            parser_ = parser;
        }

        void Spot::ParseData(const std::vector<unsigned char> &buf, string &log)
        {
            if (parser_ == nullptr)
            {
                Errorf("Spot ParseData fail: parser_ == nullptr");
                return;
            }

            bool flag = info_->resource_id.empty() ? false : info_->resource_id[0] == 'd';
            if (flag)
            {
                log = to_string(info_->id) + " " + info_->name;
            }
            if (!parser_->Parse(*this, buf, flag, log))
            {
                //异常状态不更新时间
                info_->status = XbrotherStatus::CommunicationError;
            }
        }

        string Spot::GetName()
        {
            return info_->name;
        }

        bool Spot::SetInfo(const string &board_resourceID, xbrother::Spot &template_spot, bool collect_flag)
        {
            if (info_ == nullptr)
            {
                info_ = make_shared<SpotInfo>();
            }
            info_->id = template_spot.ID();
            info_->name = template_spot.Name();
            info_->rate = template_spot.Rate();
            info_->resource_id = board_resourceID;
            info_->resource_id.append("_");
            if (template_spot.GetValue(label::Label_StandardID).empty())
            {
                info_->resource_id.append(to_string(info_->id));
            }
            else
            {
                info_->resource_id.append(template_spot.GetValue(label::Label_StandardID));
            }
            if (template_spot.ValueType() == "int")
            {
                info_->spot_type = XbrotherSpotType::SDigit;
                info_->value_type = XbrotherValueType::VInt;
                info_->last_value = static_cast<int64_t>(0);
                info_->value_upperlimit = 100;
                info_->value_lowerlimit = 1;
            }
            else if (template_spot.ValueType() == "string")
            {
                info_->spot_type = XbrotherSpotType::SConfig;
                info_->value_type = XbrotherValueType::VString;
                info_->last_value = "";
                info_->value_upperlimit = "abc";
                info_->value_lowerlimit = "abc";
            }
            else
            {
                info_->spot_type = XbrotherSpotType::SAnalog;
                info_->value_type = XbrotherValueType::VFloat;
                info_->last_value = static_cast<double>(0.0);
                info_->value_upperlimit = 100.0;
                info_->value_lowerlimit = 1.0;
            }
            info_->timestamp = std::time(0);
            info_->quality = 100.00;
            if (collect_flag)
            {
                info_->status = XbrotherStatus::Normal;
            }
            else
            {
                info_->status = XbrotherStatus::StopCollect;
            }

            return true;
        }

        void Spot::ParseData(const unsigned char *buf, int buf_len, string &log)
        {
            if (parser_ == nullptr)
            {
                Errorf("Spot ParseData fail: parser == null");
                return;
            }
            bool flag = info_->resource_id.empty() ? false : info_->resource_id[0] == 'd';
            if (flag)
            {
                log = to_string(info_->id) + " " + info_->name;
            }
            if (!parser_->Parse(*this, buf, buf_len, flag, log))
            {
                Errorf("Spot::ParseData1 fail, timestamp:%d", info_->timestamp);
                //异常状态不更新时间
                info_->status = XbrotherStatus::CommunicationError;
            }
        }

        int Spot::GetCommandID()
        {
            return info_->command_id;
        }

        void Spot::GetLimit(Poco::Dynamic::Var &upper_limit, Poco::Dynamic::Var &lower_limit)
        {
            upper_limit = info_->value_upperlimit;
            lower_limit = info_->value_lowerlimit;
        }

        void Spot::ResetLimit()
        {
            if (info_->value_type == XbrotherValueType::VInt)
            {
                info_->value_upperlimit = 100;
                info_->value_lowerlimit = 1;
            }
            else if (info_->value_type == XbrotherValueType::VString)
            {
                info_->value_upperlimit = "abc";
                info_->value_lowerlimit = "abc";
            }
            else
            {
                info_->value_upperlimit = 100.0;
                info_->value_lowerlimit = 1.0;
            }
        }

        void Spot::SetLimit(Poco::Dynamic::Var upper_limit, Poco::Dynamic::Var lower_limit)
        {
            info_->value_upperlimit = upper_limit;
            info_->value_lowerlimit = lower_limit;
        }

        void SplitParseFunc(const string &func, string &parse_func, string &parse_param)
        {
            unsigned int pos = func.find('(');
            if (pos == string::npos)
            {
                parse_func = func;
            }
            else
            {
                parse_func = func.substr(0, pos);
                pos++;
                if ((func.size() - pos - 1) > 0)
                {
                    parse_param = func.substr(pos, func.size() - pos - 1);
                }
            }
        }

        shared_ptr<xbrother::convert::converter> CreateConverter(int spot_id, const string &converter_code, const shared_ptr<xbrother::templateManage> &templateData)
        {
            string str;
            string replace_str = "y" + Poco::NumberFormatter::format(spot_id);
            string::size_type n_pos = string::npos;
            string::size_type curr_pos = 0;
            bool replace_flag = false;
            while (converter_code.find('x', curr_pos) != string::npos)
            {
                n_pos = converter_code.find('x', curr_pos);
                replace_flag = true;
                if ((n_pos > 0) && (tolower(converter_code[n_pos - 1]) >= 'a' && tolower(converter_code[n_pos - 1]) <= 'z'))
                {
                    replace_flag = false;
                }
                if ((n_pos + 1 < converter_code.size()) &&
                    (tolower(converter_code[n_pos + 1]) >= 'a' && tolower(converter_code[n_pos + 1]) <= 'z'))
                {
                    replace_flag = false;
                }
                if (replace_flag)
                {
                    str.insert(str.end(), converter_code.begin() + curr_pos, converter_code.begin() + n_pos);
                    str += replace_str;
                }
                else
                {
                    if (n_pos + 1 >= converter_code.size())
                    {
                        str.insert(str.end(), converter_code.begin() + curr_pos, converter_code.end());
                    }
                    else
                    {
                        str.insert(str.end(), converter_code.begin() + curr_pos, converter_code.begin() + n_pos + 1);
                    }
                }
                curr_pos = n_pos + 1;
                if (curr_pos >= converter_code.size())
                {
                    break;
                }
            }
            if (curr_pos < converter_code.size())
            {
                str.insert(str.end(), converter_code.begin() + curr_pos, converter_code.end());
            }
            Debugf("CreateConverter:spot(%d) (%s) %(%s)", spot_id, converter_code.c_str(), str.c_str());
            return xbrother::convert::converter::create(str, templateData);
        }
    } //namespace equipment
} // namespace xbrother
