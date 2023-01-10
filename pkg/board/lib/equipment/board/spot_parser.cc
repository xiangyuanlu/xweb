#include <time.h>
#include <iomanip>
#include <sstream>
#include "lib/util/byte_to_hex.h"
#include "lib/types/error_code.h"
#include "lib/types/spot.h"
#include "parser/parser.h"
#include "spot_parser.h"
//#include "fmt/format.h"

namespace xbrother
{
    namespace equipment
    {
        SpotParser::SpotParser() : pos_(-1), len_(0) {}

        SpotParser::~SpotParser() {}

        bool SpotParser::Parse(const Spot &spot, const unsigned char *data, size_t t, bool flag, string &res)
        {
            auto &spot_info = spot.getInfo();
            if (flag)
            {
                res += "  原始值：";
            }
            if (data == nullptr || t < 1 || len_ <= 0 || pos_ < 0)
            {
                if (data == nullptr)
                {
                    Errorf("SpotParser::Parse data is null");
                }
                if (flag)
                {
                    res += "失败";
                }
                if (Log::getLog().IsDebugEnabled())
                {
                    Errorf("spot(%s) parse failed(data=%d,t=%d,len_=%d,pos_=%d)", spot_info->resource_id.c_str(), data == nullptr ? 0 : 1, t, len_, pos_);
                }
                return false;
            }
            if (pos_ + len_ > t)
            {
                Errorf("SpotParser Parse fail: pos_ + len_ (%d)> t(%d)", pos_ + len_, t);
                return false;
            }
            std::vector<unsigned char> buf(len_);
            for (unsigned int i = 0; i < len_; i++)
            {
                buf[i] = data[i + pos_];
            }
            if (flag)
            {
                res += xbrother::util::ByteToHexBlank(buf);
                res += "  解析值：";
            }
            if (spot_info->value_type == XbrotherValueType::VFloat)
            {
                double f = 0.0;
                auto ret = xbrother::parser::Decode(spot_info->parse_func, buf, spot_info->parse_param, f);
                if (ret != SUCCESS_X)
                {
                    Errorf("spot parser: spot(%s) decode(%s,%s) failed(%d)", spot_info->resource_id.c_str(), spot_info->parse_func.c_str(), spot_info->parse_param.c_str(), ret);
                    if (flag)
                    {
                        res += get_error(ret);
                    }
                    return false;
                }
                if (flag)
                {
                    res += to_string(f);
                }
                spot_info->status = XbrotherStatus::Normal;
                //if (abs(atof(spot_info->last_value.toString().c_str()) - f * spot_info->rate) >= 0.00001 || (std::time(0) - spot_info->timestamp) >= xbrother::Globalconf::Inst()->GetInterval()) { //满足 值变化(超出5个小数点） 或者 时间超出阈值，则更新最新值
                if (abs(spot_info->last_ff - f * spot_info->rate) >= 0.00001 || (std::time(0) - spot_info->timestamp) >= xbrother::Globalconf::Inst()->GetInterval())
                { //满足 值变化(超出5个小数点） 或者 时间超出阈值，则更新最新值
                    spot_info->last_value = f;
                    if (spot_info->converter_ != nullptr)
                    {
                        if (flag)
                        {
                            res += "  转换值：";
                        }
                        if (!spot_info->converter_->exec(f))
                        {
                            Errorf("spot parser: spot(%s) convert failed", spot_info->resource_id.c_str());
                            if (flag)
                            {
                                res += "失败";
                            }
                            return false;
                        }
                        if (flag)
                        {
                            res += to_string(f);
                        }
                    }
                    /*
                    spot_info->last_value = f * spot_info->rate;
                    auto FloatRound = [](float value, int bits) {
                        stringstream s;
                        s << fixed << setprecision(bits) << value;
                        s >> value;
                        return value;
                    };
                    spot_info->last_value = FloatRound(spot_info->last_value, 5);
                    */
                    float last_f = f * spot_info->rate;
                    spot_info->last_ff = last_f;
                    spot_info->last_value = last_f;
                    spot_info->can_publish = true;
                    spot_info->timestamp = std::time(0);
                }
                else
                {
                    spot_info->can_publish = false;
                }
            }
            else if (spot_info->value_type == XbrotherValueType::VInt)
            {
                int64_t v = 0;
                auto ret = xbrother::parser::Decode(spot_info->parse_func, buf, spot_info->parse_param, v);
                if (ret != SUCCESS_X)
                {
                    Errorf("spot parser: spot(%s) decode(%s,%s) failed(%d)", spot_info->resource_id.c_str(), spot_info->parse_func.c_str(), spot_info->parse_param.c_str(), ret);
                    if (flag)
                    {
                        res += get_error(ret);
                    }
                    return false;
                }
                if (flag)
                {
                    res += to_string(v);
                }
                spot_info->status = XbrotherStatus::Normal;
                if (spot_info->last_value != static_cast<int64_t>(v * spot_info->rate) || (std::time(0) - spot_info->timestamp) >= xbrother::Globalconf::Inst()->GetInterval())
                { //满足 值变化 或者 时间超出阈值，则更新最新值
                    spot_info->last_value = v;
                    if (spot_info->converter_ != nullptr)
                    {
                        if (flag)
                        {
                            res += "  转换值：";
                        }
                        if (!spot_info->converter_->exec(v))
                        {
                            Errorf("spot parser: spot(%s) convert failed", spot_info->resource_id.c_str());
                            if (flag)
                            {
                                res += "失败";
                            }
                            return false;
                        }
                        if (flag)
                        {
                            res += to_string(v);
                        }
                    }
                    if (spot_info->rate != 1)
                        v = static_cast<int64_t>(v * spot_info->rate);
                    spot_info->last_value = v;
                    spot_info->can_publish = true;
                    spot_info->timestamp = std::time(0);
                }
                else
                {
                    spot_info->can_publish = false;
                }
            }
            else if (spot_info->value_type == XbrotherValueType::VString)
            {
                string s;
                auto ret = xbrother::parser::Decode(spot_info->parse_func, buf, spot_info->parse_param, s);
                if (ret != SUCCESS_X)
                {
                    Errorf("spot parser: spot(%s) decode(%s,%s) failed(%d)", spot_info->resource_id.c_str(), spot_info->parse_func.c_str(), spot_info->parse_param.c_str(), ret);
                    if (flag)
                    {
                        res += get_error(ret);
                    }
                    return false;
                }
                spot_info->status = XbrotherStatus::Normal;
                if (spot_info->last_value != s || (std::time(0) - spot_info->timestamp) >= xbrother::Globalconf::Inst()->GetInterval())
                { //满足 值变化 或者 时间超出阈值，则更新最新值
                    spot_info->last_value = s;
                    if (flag)
                    {
                        res += s;
                    }
                    if (spot_info->converter_ != nullptr)
                    {
                        if (flag)
                        {
                            res += "  转换值：";
                        }
                        if (!spot_info->converter_->exec(s))
                        {
                            Errorf("spot parser: spot(%s) convert failed", spot_info->resource_id.c_str());
                            if (flag)
                            {
                                res += "失败";
                            }
                            return false;
                        }
                        if (flag)
                        {
                            res += s;
                        }
                    }
                    spot_info->last_value = s;
                    spot_info->can_publish = true;
                    spot_info->timestamp = std::time(0);
                }
                else
                {
                    spot_info->can_publish = false;
                }
            }
            if (flag)
            {
                res += "  测点值：" + spot_info->last_value.toString();
            }
            //上一次是通信中断，需要重推一次
            if (spot_info->status == XbrotherStatus::CommunicationError)
            {
                spot_info->can_publish = true;
                spot_info->timestamp = std::time(0);
            }
            spot_info->status = XbrotherStatus::Normal;
            return true;
        }

        bool SpotParser::Parse(const Spot &spot, const std::vector<unsigned char> &data, bool flag, string &res)
        {
            if (data.empty())
                return false;
            return Parse(spot, &data[0], data.size(), flag, res);
        }

        bool SpotParser::Parse(const Spot &spot, const string &data)
        {
            return false;
        }

        unsigned int SpotParser::getPos() const
        {
            return pos_;
        }

        void SpotParser::setPos(unsigned int pos)
        {
            pos_ = pos;
        }

        unsigned int SpotParser::getLen() const
        {
            return len_;
        }

        void SpotParser::setLen(unsigned int len)
        {
            len_ = len;
        }

        string SpotParser::get_error(int ret)
        {
            switch (ret)
            {
            case P_FUNC_NOT_EXIST:
                return "函数不存在";
            case P_FUNC_DATA_ERROR:
                return "数据错误";
            case P_FUNC_DATA_LEN:
                return "数据长度错误";
            case P_FUNC_PARAM_ERROR:
                return "参数错误";
            default:
                return to_string(ret);
            }
        }
    } //namespace equipment
} // namespace xbrother
