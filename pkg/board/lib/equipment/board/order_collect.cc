#include "order_collect.h"

#include "common/log.h"
#include "lib/types/error_code.h"
#include "lib/types/command_logger.h"
#include "lib/util/x_format.h"
#include "parser/parser.h"
#include <iostream>
#include "board_info.h"
#include <sstream>
#include <iostream>
namespace xbrother
{
    namespace equipment
    {
        OrderCollect::OrderCollect(const shared_ptr<CommandInfo> &cmd_info, const shared_ptr<xbrother::binary_driver::Flow> &flow)
        {
            cmd_ = cmd_info;
            flow_ = flow;
        }

        OrderCollect::~OrderCollect()
        {
        }

        int OrderCollect::Collect(Board &board)
        {
            std::vector<unsigned char> buf;
            shared_ptr<CommandLogInfo> new_info = nullptr;
            auto cmd = cmd_.lock();
            int ret = SUCCESS_X;
            if (cmd == nullptr || cmd->write_flag)
            {
                return EQUIPMENT_COLLECT_CMD_ERROR;
            }
            if (flow_ == nullptr)
            {
                return EQUIPMENT_COLLECT_ERROR;
            }
            if (board.NeedLog())
            {
                new_info = make_shared<CommandLogInfo>();
                new_info->command_id = cmd->id;
                new_info->error_code = SUCCESS_X;
            }
            for (auto &node : flow_->getFlowControl())
            {
                if (node == nullptr)
                {
                    return EQUIPMENT_COLLECT_ERROR;
                }
                ret = node->DoActions();
                if (new_info != nullptr)
                {
                    string str = xbrother::util::NowTimeF();
                    str += " ";
                    str += node->GetType();
                    str += ": ";
                    if (node->getValue() != nullptr)
                    {
                        str += node->getValue()->getHex();
                    }
                    new_info->content.push_back(str);
                }
                if (ret != SUCCESS_X)
                {
                    Errorf("%s %s(error=%d):%s", board.GetResource().c_str(), node->GetType().c_str(),
                           ret, node->getValue() == nullptr ? "" : node->getValue()->getHex().c_str());
                    if (new_info != nullptr)
                    {
                        new_info->error_code = ret;
                        board.LogCommand(new_info);
                    }
                    return ret;
                }
                if (node->getType() == xbrother::binary_driver::NodeType::recvnode)
                {
                    node->GetData(buf);
                }
                Infof("%s %s:%s", board.GetResource().c_str(), node->GetType().c_str(),
                      node->getValue() == nullptr ? "" : node->getValue()->getHex().c_str());
            }

            //解析数据
            string res;
            bool log_flag = board.IsDebug();
            for (auto &spot : cmd->spots)
            {
                if (log_flag && new_info != nullptr)
                {
                    res.clear();
                    spot->ParseData(buf, res);
                    new_info->content.push_back(res);
                }
                else
                {
                    spot->ParseData(buf, res);
                }
            }

            if (new_info != nullptr)
            {
                std::vector<shared_ptr<xbrother::publisher::ISpotInfo>> spots(cmd->spots.begin(), cmd->spots.end());
                board.LogCommand(new_info, spots);
            }

            return ret;
        }

        int OrderCollect::Control(Board &board, const string &value)
        {
            shared_ptr<CommandLogInfo> new_info = nullptr;
            auto cmd = cmd_.lock();
            int ret = SUCCESS_X;
            if (cmd == nullptr || !cmd->write_flag)
            {
                Errorf("OrderCollect Control fail: cmd == nullptr || !cmd->write_flag");
                return AGENT_CONTROL_ERROR;
            }
            string new_value = value;
            string resource_id;
            for (auto &spot : cmd->spots)
            {
                auto spot_info = spot->getInfo();
                resource_id = spot_info->resource_id;
                {
                    if (spot_info->value_type == xbrother::VFloat)
                    {
                        double d_v = 0.0;
                        spot_info->last_value = atof(value.c_str());
                        //执行Converter
                        if (spot_info->converter_ != nullptr)
                        {
                            spot_info->converter_->exec(d_v);
                        }
                        else
                        {
                            d_v = atof(value.c_str());
                        }
                        d_v *= spot_info->rate;
                        new_value = to_string(d_v);
                    }
                    else if (spot_info->value_type == xbrother::VInt)
                    {
                        int64_t i_v = 0;
                        spot_info->last_value = atoll(value.c_str());
                        //执行Converter
                        if (spot_info->converter_ != nullptr)
                        {
                            spot_info->converter_->exec(i_v);
                        }
                        else
                        {
                            i_v = atoll(value.c_str());
                        }
                        i_v = static_cast<int64_t>(i_v * spot_info->rate);
                        new_value = to_string(i_v);
                    }
                    else
                    {
                        spot_info->last_value = value;
                        //执行Converter
                        if (spot_info->converter_ != nullptr)
                        {
                            spot_info->converter_->exec(new_value);
                        }
                    }
                }
                if (!spot_info->parse_func.empty())
                {
                    std::vector<unsigned char> buf;
                    if (!xbrother::parser::Encode(spot_info->parse_func, new_value, spot_info->parse_param, buf))
                    {
                        Errorf("%s control failed: encode(%s)(%s) error", spot_info->resource_id.c_str(), spot_info->parse_func.c_str(), new_value.c_str());
                    }
                    else
                    {
                        new_value.assign(buf.begin(), buf.end());
                    }
                }
                break;
            }
            //发包
            if (board.NeedLog())
            {
                new_info = make_shared<CommandLogInfo>();
                new_info->command_id = cmd->id;
                new_info->error_code = SUCCESS_X;
            }
            for (auto &node : flow_->getFlowControl())
            {
                if (node == nullptr)
                {
                    Errorf("OrderCollect Control fail: node == nullptr");
                    return EQUIPMENT_COLLECT_ERROR;
                }
                node->AddParam("value", new_value);

                if (node->getType() == xbrother::binary_driver::NodeType::sendnode && node->getValue() != nullptr)
                {
                    node->getValue()->clear();
                }
                if (node->getType() == xbrother::binary_driver::NodeType::recvnode)
                {
                    node->InitPacketValue();
                }
                else if (node->getType() == xbrother::binary_driver::NodeType::sendnode)
                {
                    Errorf("send:%s", node->getValue()->getHex().c_str());
                }
                ret = node->DoActions();
                if (new_info != nullptr)
                {
                    string str = node->GetType();
                    str += ": ";
                    if (node->getValue() != nullptr)
                    {
                        str += node->getValue()->getHex();
                    }
                    new_info->content.push_back(str);
                }
                if (ret != SUCCESS_X)
                {
                    Errorf("%s %s(error=%d):%s", resource_id.c_str(), node->GetType().c_str(), ret, node->getValue() == nullptr ? "" : node->getValue()->getHex().c_str());
                    if (new_info != nullptr)
                    {
                        new_info->error_code = ret;
                        board.LogCommand(new_info);
                    }
                    return ret;
                }
                Infof("%s %s:%s", resource_id.c_str(), node->GetType().c_str(), node->getValue() == nullptr ? "" : node->getValue()->getHex().c_str());
            }
            if (new_info != nullptr)
            {
                std::vector<shared_ptr<xbrother::publisher::ISpotInfo>> spots(cmd->spots.begin(), cmd->spots.end());
                board.LogCommand(new_info, spots);
            }
            return SUCCESS_X;
        }

        shared_ptr<xbrother::binary_driver::Flow> OrderCollect::GetFlow()
        {
            return flow_;
        }
    } //namespace equipment
} // namespace xbrother
