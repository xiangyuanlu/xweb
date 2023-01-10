#ifndef XBROTHER_COMMAND_INFO_H
#define XBROTHER_COMMAND_INFO_H

#include <memory>
#include <vector>
#include <limits>
#include <string>

#include "lib/drivers/binary/flow.h"

#include "spot_info.h"

using namespace std;

namespace xbrother {
    namespace equipment {
        class Board;

//命令执行者，提供两个接口：数据采集、控制下发
        class ICommandExecuter {
        public:
            ICommandExecuter() {};

            virtual ~ICommandExecuter() {};

            /**
            数据采集：与设备交互，并实现测点数据解析

            @param  [in] board 板卡信息

            @return  成功SUCCESS_X 失败 参考 lib/types/error_code.h

            @remark  备注
            */
            virtual int Collect(Board &board) = 0;

            /**
            下发控制：实现修改设备控制测点值到

            @param  [in] board 板卡信息
            @param  [in] value 设置的值，由用户输入

            @return  成功SUCCESS_X 失败 参考 lib/types/error_code.h

            @remark  备注
            */
            virtual int Control(Board &board, const string &value) = 0;
        };

        struct CommandInfo {
            bool write_flag;
            int id;
            int priority;
            int64_t collect_total;
            int64_t collect_success;
            int64_t last_collect_timestamp;
            shared_ptr<ICommandExecuter> executer;
            std::vector<shared_ptr<Spot>> spots;

            CommandInfo() :
                    id(0),
                    priority(std::numeric_limits<int>::max()),
                    collect_total(0),
                    collect_success(0),
                    write_flag(false),
                    last_collect_timestamp(0) {

            }
        };
    } // namespace equipment
} // namespace xbrother

#endif //XBROTHER_COMMAND_INFO_H
