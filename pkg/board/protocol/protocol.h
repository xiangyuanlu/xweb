#pragma once
#include <string>
#include <vector>
#include "handy/file.h"
#include "common/log.h"

using namespace std;
namespace xbrother {
    namespace protocol {
        struct Actions {
            std::vector<string> Params;
            string Name;
        };
        struct Fields {
            int Value_source;
            string Padding_value;
            string Convert_function;
            string Name;
            string Desc;
            string Parse_function;
            int Padding_mode;
            int Length;
            string Default;
        };
        struct Flow_control {
            int Id;
            int Type;
            std::vector<Actions> Actions_;
            int Packet_id;
            string Params;
        };
        struct Flows {
            string Id;
            std::vector<Flow_control> Flow_control_;
        };
        struct Packets {
            int Id;
            string Desc;
            std::vector<Actions> Actions_;
            std::vector<string> Fields;
        };
        struct Protocol {
            std::vector<string> Params;
            string Private;
            std::vector<Fields> Fields_;
            std::vector<Packets> Packets_;
            std::vector<Flows> Flows_;
            string Protocol;
            string Description;
            std::vector<string> Transfer;
        };

        class protocol {
        public:
            static bool setTemplateDir(const string &dirPath) {
                if (handy::file::dirExists(dirPath)) {
                    dirPath_ = dirPath;
                    Infof("template set template dir path:%s", dirPath.c_str());
                    return true;
                }
                Errorf("set template dir is not exists path:%s", dirPath_.c_str());
                return false;
            }

            static bool unmarshal_protocol(const string &file, Protocol &pro) noexcept;

            static bool marshal_protocol(const Protocol &pro, string &data) noexcept;

        private:
            //解析协议内容
            static bool unmarshal(const string &data, Protocol &pro) noexcept;

            static string dirPath_;
        };
    } // namespace protocol
} //namespace xbrother